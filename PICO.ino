// PICO 3.3 desk pet firmware (NodeMCU V1.0 / ESP-12E, SH1106 128x64 OLED).
// Sketch folder and this file must both be named PICO_3_3. Build as ESP8266 NodeMCU 1.0 (ESP-12E).
// Libraries: Adafruit GFX, Adafruit SH110X, QRCode (ricmoo). Board package: ESP8266 Arduino core 3.x.

// Module order matters: each header only uses names defined earlier, or declared in core.h.
#include "config.h"
#include "core.h"
#include "pet.h"
#include "games.h"
#include "tools.h"
#include "ui.h"
#include "power.h"
#include "input.h"
#include "webui.h"
#include "web.h"

// ======================= boot animation =======================
static void bootEyes(int off, int h) {
  display.clearDisplay();
  int r = min(h / 2, 8);
  display.fillRoundRect(22 + off, 28 - h / 2, 28, h, r, WHITE);
  display.fillRoundRect(78 + off, 28 - h / 2, 28, h, r, WHITE);
  display.display();
}

void bootAnim() {
  for (int h = 2; h <= 34; h += 4) {
    bootEyes(0, h);
    delay(25);
  }
  int look[3] = { -10, 10, 0 };
  for (uint8_t k = 0; k < 3; k++) {
    bootEyes(look[k], 34);
    delay(250);
  }
  for (uint8_t k = 0; k < 2; k++) {
    bootEyes(0, 4);
    delay(70);
    bootEyes(0, 34);
    delay(120);
  }
  display.clearDisplay();
  center("Hi, I'm", 14, 1);
  center(cfg.name, 28, strlen(cfg.name) <= 10 ? 2 : 1);
  display.display();
  delay(1000);
}

// Halts with the LED blinking. Used only for hardware faults that need rewiring or a reflash.
static void faultHalt(uint16_t onMs, uint16_t offMs) {
  for (;;) {
    ledWrite(true);
    delay(onMs);
    ledWrite(false);
    delay(offMs);
    yield();
  }
}

// ======================= setup =======================
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_OFF);
  WiFi.persistent(false);

  btn[0].pin = PIN_BTN1;
  btn[1].pin = PIN_BTN2;
  btn[2].pin = PIN_BTN3;
  btn[3].pin = PIN_BTN4;
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(btn[i].pin, INPUT_PULLUP);
    btn[i].raw = false;
    btn[i].stable = false;
    btn[i].longSent = true;
    btn[i].chg = 0;
    btn[i].down = 0;
  }
  pinMode(PIN_LED, OUTPUT);
  ledWrite(false);
  randomSeed(RANDOM_REG32);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println(F("OLED not found (check wiring and address 0x3C / 0x3D)"));
    faultHalt(150, 150);
  }
  display.clearDisplay();

  // Deep-sleep wake info. Timer wake only happens when D0 is wired to RST (DEEP_TIMER_WAKE).
  bool timerWake = (ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE);
  RtcBlk rb = { 0, 0, 0 };
  ESP.rtcUserMemoryRead(0, (uint32_t*)&rb, sizeof rb);
  bool wasAsleep = (rb.magic == RTC_MAGIC);
  RtcBlk zero = { 0, 0, 0 };
  ESP.rtcUserMemoryWrite(0, (uint32_t*)&zero, sizeof zero);
  if (timerWake) {
    oledPower(false);
  } else {
    center("PICO BOOTING...", 28, 1);
    display.display();
  }

  // Web routes and OTA progress are registered before the portal can start.
  registerWebRoutes();
  Update.onProgress(otaProgress);

  // Never format on mount failure: that would silently erase the pet's saved data.
  if (!LittleFS.begin()) {
    Serial.println(F("FATAL: LittleFS mount failed. Filesystem was NOT formatted."));
    display.clearDisplay();
    center("STORAGE ERROR", 20, 1);
    center("Check LittleFS", 36, 1);
    display.display();
    faultHalt(150, 850);
  }
  loadState();
  batteryBoot();
  applySettings();
  for (uint8_t wi = 0; wi < 4; wi++)
    if (homeRotateMask & (1U << wi)) {
      homeWidget = wi;
      break;
    }
  loadCustomAnimation();
  pomoLeft = POMO_WORK_MS;

  // Clock: a timer wake keeps the clock running across the sleep; a button (RST) wake does not.
  if (wasAsleep) {
    if (timerWake && clkValid) {
      clkBase += rb.slept;
      clkOk = (rb.setFlag != 0);
    } else {
      clkOk = false;
    }
  }

  if (!timerWake) bootAnim();

  if (strlen(stSsid) > 0 && !timerWake) {
    display.clearDisplay();
    center("Syncing time...", 28, 1);
    display.display();
    ntpSync();
  }
  delay(300);

  uint32_t now = millis();
  lastAct = now;
  nextBlink = now + 2000UL;
  nextLook = now + 3000UL;
  pressWin = now;
  nextEvent = now + 10000UL + (uint32_t)random(20001);
  homeRotateAt = now + (uint32_t)homeRotateSeconds * 1000UL;
  nextSave = now + 60000UL;
  batRemindAt = now;   // batteryBoot() already set this; kept explicit for clarity
  setEmo(E_HAPPY, 3000);

  if (timerWake) {
    sleeping = true;                     // sleep again at once unless an alert fires
    sleepSince = now;
  } else {
    say(PICK(D_START), 4000);
  }
  Serial.println(F("PICO 3.3 ready"));
}

// ======================= loop =======================
void loop() {
  static uint32_t nextClockSave = 0;
  if (!nextClockSave) nextClockSave = millis() + 600000UL;

  btnUpdate();
  chaosUpdate();
  handleInput();
  tickStats();
  clockTick();
  reminderSchedule();
  reminderActivate();
  reminderUpdate();
  catSleepScheduleUpdate();
  eventsUpdate();

  if (screen == S_HOME && !sleeping && !msgOn && due(homeRotateAt)) {
    for (uint8_t tries = 0; tries < 4; tries++) {
      homeWidget = (homeWidget + 1) % 4;
      if (homeRotateMask & (1U << homeWidget)) break;
    }
    homeRotateAt = millis() + (uint32_t)homeRotateSeconds * 1000UL;
  }

  gamesUpdate();
  updateEmotion();
  ledUpdate();
  portalUpdate();
  showUpdate();
  pomoUpdate();
  rndUpdate();
  batteryUpdate();
  deepIdleUpdate();

  if (!sleeping && !oledOn) oledPower(true);

  // Light sleep (screen off, Wi-Fi off) after falling asleep for NAP_AFTER_MS.
  if (napOn && sleeping && !portalOn && screen == S_HOME &&
      due(sleepSince + (uint32_t)napAfterS * 1000UL)) {
    oledPower(false);
    powerNap();
  }

  render();

  // Auto-dim follows the clock; re-check every 5 s.
  static uint32_t nextDimCheck = 0;
  if (due(nextDimCheck)) {
    nextDimCheck = millis() + 5000UL;
    brightApply(false);
  }

  // Clock drifts when the MCU runs unattended: persist the current time every 10 minutes.
  if (clkValid && due(nextClockSave)) {
    nextClockSave = millis() + 600000UL;
    scheduleSave(0);
  }

  if (dirty && due(nextSave)) saveState();
  yield();
}
