#pragma once
// PICO 3.3 power: battery monitor and auto-off, light-sleep nap, deep sleep, NTP sync.

// ======================= battery =======================
// Called at boot: one averaged reading. The critical count starts at zero, so auto-off still
// needs BATTERY_CRITICAL_COUNT readings in a row (a single noisy boot sample cannot sleep the pet).
void batteryBoot() {
  if (!BATTERY_MONITOR_ENABLED) return;
  batMv = batteryReadMv();
  batPct = batteryPct(batMv);
  batValid = true;
  batLow = batMv < BATTERY_WARN_MV;
  batCritCount = 0;
  batNextRead = millis() + BATTERY_READ_MS;
  batRemindAt = millis();
  if (batLow) batBannerUntil = millis() + BATTERY_BANNER_MS;
}

// Protects the cell: save, show a notice, and sleep with no wake timer (RST wakes).
void batteryAutoOff() {
  saveState();
  oledPower(true);
  display.clearDisplay();
  center("BATTERY LOW", 14, 1);
  center("Charge me.", 30, 1);
  center("Sleeping to protect cell", 46, 1);
  display.display();
  delay(2500);
  deepSleepNow(0);
}

// Periodic sample with smoothing; warns, then auto-offs after repeated critical readings.
void batteryUpdate() {
  if (!BATTERY_MONITOR_ENABLED) return;
  if (!due(batNextRead)) return;
  batNextRead = millis() + BATTERY_READ_MS;
  uint16_t raw = batteryReadMv();
  batMv = (uint16_t)((batMv * 4UL + raw) / 5UL);      // EMA, alpha 0.2
  batPct = batteryPct(batMv);

  // Hysteresis: clear the low flag only after recovering 50 mV above the threshold.
  if (!batLow && batMv < BATTERY_WARN_MV) batLow = true;
  else if (batLow && batMv > BATTERY_WARN_MV + 50) batLow = false;

  if (batMv < BATTERY_CRITICAL_MV) {
    if (batCritCount < 255) batCritCount++;
    if (batCritCount >= BATTERY_CRITICAL_COUNT) batteryAutoOff();
  } else {
    batCritCount = 0;
  }

  // Low-battery banner on boot-time schedule and every BATTERY_REMIND_MS while low.
  if (batLow && due(batRemindAt)) {
    batBannerUntil = millis() + BATTERY_BANNER_MS;
    batRemindAt = millis() + BATTERY_REMIND_MS;
    if (screen == S_HOME && !sleeping) say(PICK(D_BATLOW), 4000);
  }
}

// ======================= light sleep (nap) =======================
// Seconds until the next reminder or Pomodoro end (0xFFFFFFFF if none).
uint32_t secsToNextAlarm() {
  uint32_t best = 0xFFFFFFFFUL;
  if (clkOk) {
    uint32_t t = nowSecs() % 86400UL;
    for (uint8_t i = 0; i < MAX_NOTES; i++) {
      if (!notes[i].used || !notes[i].en) continue;
      uint32_t tgt = ((uint32_t)notes[i].hh * 60 + notes[i].mm) * 60;
      uint32_t d = (tgt + 86400UL - t) % 86400UL;
      if (d == 0) d = 86400UL;
      if (d < best) best = d;
    }
  }
  if (pomoRun) {
    uint32_t r = pomoRemain() / 1000UL;
    if (r < best) best = r;
  }
  return best;
}

// Screen off + CPU light sleep (Wi-Fi off). Any button pulls its pin low and wakes the CPU.
// Wakes at most every napSliceS, or when an alarm is due, so reminders stay on time.
void powerNap() {
  for (uint8_t i = 0; i < 4; i++)
    if (!digitalRead(btn[i].pin)) return;     // button held: let the loop handle it
  uint32_t sl = napSliceS;
  uint32_t nextAlarm = secsToNextAlarm();
  if (nextAlarm < sl) sl = nextAlarm < 1 ? 1 : nextAlarm;

  for (uint8_t i = 0; i < 4; i++) gpio_pin_wakeup_enable(GPIO_ID_PIN(btn[i].pin), GPIO_PIN_INTR_LOLEVEL);
  wifi_set_opmode_current(NULL_MODE);
  wifi_fpm_set_sleep_type(LIGHT_SLEEP_T);
  wifi_fpm_open();
  wifi_fpm_do_sleep((uint32_t)sl * 1000000UL);
  uint32_t t0 = millis();
  while (millis() - t0 < sl * 1000UL) {        // returns at once when a button is pressed
    bool pressed = false;
    for (uint8_t i = 0; i < 4; i++)
      if (!digitalRead(btn[i].pin)) pressed = true;
    if (pressed) break;
    yield();
  }
  wifi_fpm_close();
  gpio_pin_wakeup_disable();
}

// ======================= deep sleep =======================
// secs == 0: sleep until the RST button. secs > 0: timer wake (needs D0 -> RST).
void deepSleepNow(uint32_t secs) {
  screen = S_HOME;
  saveState();
  RtcBlk r = { RTC_MAGIC, secs, clkOk ? 1U : 0U };
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&r, sizeof r);
  oledPower(false);
  ledWrite(false);
  if (secs == 0) {
    ESP.deepSleep(0, WAKE_RF_DISABLED);
  } else {
    if (secs > SLEEP_MAX_S) secs = SLEEP_MAX_S;
    ESP.deepSleep((uint64_t)secs * 1000000ULL, WAKE_RF_DISABLED);
  }
  // not reached
}

// Idle deep sleep (after a long nap), only when timer wake is wired.
void deepIdleUpdate() {
  if (!DEEP_TIMER_WAKE || deepAfterMin == 0) return;
  if (!sleeping || portalOn || pomoRun || pendingNote >= 0 || activeNote >= 0) return;
  if (screen != S_HOME) return;
  if (!due(sleepSince + (uint32_t)deepAfterMin * 60000UL)) return;
  uint32_t secs = secsToNextAlarm();
  if (secs == 0xFFFFFFFFUL) secs = SLEEP_MAX_S;
  if (secs < 5) secs = 5;
  deepSleepNow(secs);
}

// ======================= NTP boot sync (optional) =======================
// Joins the home network briefly, sets the clock from NTP, then turns Wi-Fi off.
// On failure the saved clock is kept (shown as "stale" until set from the phone).
bool ntpSync() {
  if (strlen(stSsid) == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.begin(stSsid, stPass);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000UL) {
    delay(100);
    yield();
  }
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return false;
  }
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");   // UTC; offset applied below
  time_t utc = 0;
  t0 = millis();
  while ((utc = time(nullptr)) < 1700000000L && millis() - t0 < 10000UL) {
    delay(200);
    yield();
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  if (utc < 1700000000L) return false;
  clkBase = (uint32_t)((int32_t)utc + (int32_t)tzMin * 60);
  clkMs = millis();
  clkValid = true;
  clkOk = true;
  scheduleSave(1000UL);
  return true;
}
