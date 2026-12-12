#pragma once
// PICO 3.3 web: Wi-Fi setup portal (AP + DNS captive redirect), HTTP API, custom animation storage, OTA.
// Included after webui.h (DASH_PAGE) and before PICO_3_3.ino's setup().

// ======================= portal lifecycle =======================
void startPortal() {
  if (portalOn) {
    screen = S_PORTAL;
    return;
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress ip = WiFi.softAPIP();
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", ip);
  web.begin();
  portalOn = true;
  portalEnd = millis() + PORTAL_TIMEOUT_MS;
  screen = S_PORTAL;
  touch();
}

void stopPortal() {
  web.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  portalOn = false;
  if (dirty) saveState();
}

void portalUpdate() {
  if (!portalOn) return;
  dns.processNextRequest();
  web.handleClient();
  if (due(portalEnd)) {
    stopPortal();
    if (screen == S_PORTAL) screen = S_MENU;
  }
}

void webKeep() {
  portalEnd = millis() + PORTAL_TIMEOUT_MS;
  touch();
}

void sendJ(const String& j) {
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}
void sendOk() {
  sendJ(F("{}"));
}
void sendErr() {
  web.send(400, "application/json", F("{}"));
}

// Captive-portal redirect for any unknown URL.
void hCatch() {
  web.sendHeader("Location", "http://192.168.4.1/");
  web.send(302, "text/plain", "");
}

void pageRoot() {
  webKeep();
  web.sendHeader("Cache-Control", "no-cache");
  web.send_P(200, PSTR("text/html"), DASH_PAGE);
}

// ======================= helpers =======================
String jsonEsc(const char* s) {
  String o;
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') {
      o += '\\';
      o += c;
    } else if ((uint8_t)c < 32) {
      o += ' ';
    } else {
      o += c;
    }
  }
  return o;
}
String hm(uint16_t m) {
  char b[8];
  snprintf(b, sizeof b, "%02u:%02u", m / 60, m % 60);
  return String(b);
}
int parseHM(const String& t, int def) {
  int h, m;
  if (sscanf(t.c_str(), "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) return h * 60 + m;
  return def;
}

// Trims and sanitises a web text field into a fixed buffer (no '|', '=', CR or LF).
void webText(const String& in, char* out, size_t cap) {
  String t = in;
  t.replace('\r', ' ');
  t.replace('\n', ' ');
  t.trim();
  t.toCharArray(out, cap);
  cleanField(out);
}

// ======================= desk utilities =======================
void hUtility() {
  webKeep();
  String a = web.arg("a");
  if (a == "text") {
    String t = web.arg("txt");
    t.replace('\r', ' ');
    t.replace('\n', ' ');
    t.trim();
    if (!t.length()) { sendErr(); return; }
    webText(t, boardText, sizeof boardText);
    wakeUp();
    screen = S_TEXT;
  } else if (a == "exam") {
    int y, m, d;
    String ds = web.arg("date");
    if (sscanf(ds.c_str(), "%d-%d-%d", &y, &m, &d) != 3 || y < 2000 || y > 2100 || m < 1 || m > 12 ||
        d < 1 || d > monthDays(y, m)) { sendErr(); return; }
    webText(web.arg("name"), examName, sizeof examName);
    examDay = daysFromCivil(y, m, d);
  } else if (a == "qr") {
    String t = web.arg("txt");
    t.trim();
    if (!t.length() || t.length() > 52) { sendErr(); return; }
    t.toCharArray(qrText, sizeof qrText);
    cleanField(qrText);
    qrVersion = (t.length() <= 17) ? 1 : ((t.length() <= 32) ? 2 : 3);
    if (qrcode_initText(&qrCode, qrBuffer, qrVersion, ECC_LOW, qrText) < 0) { sendErr(); return; }
    qrReady = true;
    homeRotateAt = millis() + (uint32_t)homeRotateSeconds * 1000UL;
    wakeUp();
    screen = S_QR;
  } else if (a == "home") {
    homeRotateMask = constrain(web.arg("mask").toInt(), 1, 15);
    homeRotateSeconds = constrain(web.arg("secs").toInt(), 3, 60);
    for (uint8_t i = 0; i < 4; i++)
      if (homeRotateMask & (1U << i)) { homeWidget = i; break; }
    homeRotateAt = millis() + (uint32_t)homeRotateSeconds * 1000UL;
  } else {
    sendErr();
    return;
  }
  scheduleSave(1000UL);
  sendOk();
}

void hQRPreview() {
  webKeep();
  if (!qrReady || !qrCode.size) { web.send(404, "text/plain", F("QR not generated")); return; }
  String out;
  out.reserve((size_t)qrCode.size * qrCode.size + 8);
  out += String(qrCode.size);
  out += '\n';
  for (uint8_t y = 0; y < qrCode.size; y++)
    for (uint8_t x = 0; x < qrCode.size; x++)
      out += qrcode_getModule(&qrCode, x, y) ? '1' : '0';
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "text/plain", out);
}

// ======================= state API =======================
void hApiS() {
  String j;
  j.reserve(4096);
  char b[48];
  j += F("{\"name\":\"");
  j += jsonEsc(cfg.name);
  j += '"';
  for (uint8_t i = 0; i < PRM_N; i++) {
    j += F(",\"");
    j += PRM[i].k;
    j += F("\":");
    j += prmGet(PRM[i]);
  }
  j += F(",\"dimFrom\":\"");
  j += hm(dimFromM);
  j += F("\",\"dimTo\":\"");
  j += hm(dimToM);
  j += F("\",\"tz\":");
  j += (int)tzMin;
  j += F(",\"ssid\":\"");
  j += jsonEsc(stSsid);
  j += F("\",\"hasPass\":");
  j += stPass[0] ? 1 : 0;

  // clock
  j += F(",\"clk\":\"");
  String clk, date;
  if (clkValid) {
    int y, m, d, hh, mi, ss, wd;
    civil(nowSecs(), y, m, d, hh, mi, ss, wd);
    if (clk12) snprintf(b, sizeof b, "%d:%02d %s", hh % 12 ? hh % 12 : 12, mi, hh >= 12 ? "PM" : "AM");
    else snprintf(b, sizeof b, "%02d:%02d", hh, mi);
    clk = b;
    snprintf(b, sizeof b, "%s %d %s %d", DN[wd], d, MN[m], y);
    date = b;
  }
  j += clk;
  j += F("\",\"date\":\"");
  j += date;
  j += F("\",\"clkOk\":");
  j += clkOk ? 1 : 0;

  // battery
  j += F(",\"batMv\":");
  j += (unsigned int)batMv;
  j += F(",\"batPct\":");
  j += (unsigned int)batPct;
  j += F(",\"batValid\":");
  j += batValid ? 1 : 0;
  j += F(",\"batLow\":");
  j += batLow ? 1 : 0;

  // face / screen
  j += F(",\"sleep\":");
  j += sleeping ? 1 : 0;
  j += F(",\"oled\":");
  j += oledOn ? 1 : 0;
  j += F(",\"scr\":");
  j += (int)screen;
  j += F(",\"hold\":");
  j += faceHold ? 1 : 0;
  j += F(",\"hemo\":");
  j += (int)holdEmo;
  j += F(",\"shOn\":");
  j += screen == S_SHOW ? 1 : 0;
  j += F(",\"shRand\":");
  j += showRandom ? 1 : 0;
  j += F(",\"shPause\":");
  j += showPaused ? 1 : 0;
  j += F(",\"shIdx\":");
  j += (int)showIdx;

  // countdown
  j += F(",\"cdn\":\"");
  j += jsonEsc(cdName);
  j += F("\",\"cdd\":\"");
  if (cdTarget) {
    int y, m, d, hh, mi, ss, wd;
    civil(cdTarget, y, m, d, hh, mi, ss, wd);
    snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, d);
    j += b;
  }
  j += F("\",\"cdl\":");
  if (cdTarget && clkOk) j += (long)((int32_t)(cdTarget / 86400UL) - (int32_t)(nowSecs() / 86400UL));
  else j += F("null");

  // menu names
  j += F(",\"menu\":[");
  for (uint8_t i = 0; i < MENU_N; i++) {
    if (i) j += ',';
    j += '"';
    j += MENU[i];
    j += '"';
  }
  j += F("],\"notes\":[");
  bool first = true;
  for (uint8_t i = 0; i < MAX_NOTES; i++) {
    if (!notes[i].used) continue;
    if (!first) j += ',';
    first = false;
    j += F("{\"i\":");
    j += i;
    snprintf(b, sizeof b, ",\"t\":\"%02d:%02d\"", notes[i].hh, notes[i].mm);
    j += b;
    j += F(",\"m\":\"");
    j += jsonEsc(notes[i].text);
    j += F("\",\"en\":");
    j += notes[i].en ? 1 : 0;
    j += F(",\"pri\":");
    j += notes[i].priority;
    j += F(",\"rep\":");
    j += notes[i].repeatMin;
    j += F(",\"daily\":");
    j += notes[i].daily ? 1 : 0;
    j += '}';
  }
  j += ']';

  // pomodoro, stopwatch, device
  j += F(",\"po\":{\"r\":");
  j += pomoRun ? 1 : 0;
  j += F(",\"l\":");
  j += (unsigned long)pomoRemain();
  j += F(",\"b\":");
  j += pomoBreak ? 1 : 0;
  j += F("},\"sw\":{\"r\":");
  j += swRun ? 1 : 0;
  j += F(",\"ms\":");
  j += (unsigned long)swElapsed();
  j += F(",\"lap\":");
  j += (unsigned long)swLap;
  int32_t left = (int32_t)(portalEnd - millis());
  j += F("},\"pl\":");
  j += (portalOn && left > 0) ? left / 1000 : 0;
  j += F(",\"up\":");
  j += (unsigned long)(millis() / 1000);
  j += F(",\"heap\":");
  j += (unsigned long)ESP.getFreeHeap();
  j += F(",\"gp\":");
  j += (unsigned long)gamesPlayed;
  j += F(",\"pk\":");
  j += (unsigned long)pokes;
  j += F(",\"version\":\"" PICO_VERSION "\"");
  j += F(",\"adaptive\":");
  j += adaptiveOn ? 1 : 0;
  j += F(",\"adaptStrength\":");
  j += adaptStrength;
  j += F(",\"animFrames\":");
  j += customFrameCount;
  j += F(",\"catOn\":");
  j += catModeOn ? 1 : 0;
  j += F(",\"catMood\":");
  j += catMood;
  j += F(",\"catMoodName\":\"");
  j += CAT_MOODS[catMood];
  j += '"';
  j += F(",\"chaos\":");
  j += chaosOn ? 1 : 0;
  j += F(",\"sleepSchedule\":");
  j += scheduleSleepOn ? 1 : 0;
  j += F(",\"bedtime\":");
  j += bedtimeMin;
  j += F(",\"wakeTime\":");
  j += wakeTimeMin;
  j += F(",\"game\":{\"tttCursor\":");
  j += tttCursor;
  j += F(",\"tttResult\":");
  j += tttResult;
  j += F(",\"tttWins\":");
  j += tttWins;
  j += F(",\"dodgeScore\":");
  j += dodgeScore;
  j += F(",\"dodgeBest\":");
  j += dodgeBest;
  j += F(",\"dodgeOver\":");
  j += dodgeOver ? 1 : 0;
  j += F(",\"dodgeX\":");
  j += dodgeX;
  j += F("},\"boardText\":\"");
  j += jsonEsc(boardText);
  j += F("\",\"examName\":\"");
  j += jsonEsc(examName);
  j += F("\",\"examDay\":");
  j += (long)examDay;
  j += F(",\"homeMask\":");
  j += homeRotateMask;
  j += F(",\"homeSecs\":");
  j += homeRotateSeconds;
  j += F(",\"qrText\":\"");
  j += jsonEsc(qrText);
  j += '"';
  sendJ(j);
}

// OLED frame buffer as hex (byte = x + 128 * (y / 8), bit = y % 8)
void hScreen() {
  const uint8_t* buf = display.getBuffer();
  static const char H[] = "0123456789abcdef";
  String s;
  s.reserve(2060);
  for (uint16_t i = 0; i < 1024; i++) {
    s += H[buf[i] >> 4];
    s += H[buf[i] & 15];
  }
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "text/plain", s);
}

// ======================= face, speech, display =======================
void hFace() {
  webKeep();
  if (web.arg("hold").toInt()) {
    holdEmo = constrain(web.arg("emo").toInt(), 0, 11);
    faceHold = true;
    wakeUp();
    screen = S_HOME;
    msgOn = false;
  } else {
    faceHold = false;
    emoUntil = 0;
  }
  sendOk();
}

void hSay() {
  webKeep();
  char tx[61];
  web.arg("txt").toCharArray(tx, sizeof tx);
  String t(tx);
  t.replace('\r', ' ');
  t.replace('\n', ' ');
  t.trim();
  Emo e = (Emo)constrain(web.arg("emo").toInt(), 0, 11);
  uint32_t ms = (uint32_t)constrain(web.arg("ms").toInt(), 2, 120) * 1000UL;
  wakeUp();
  screen = S_HOME;
  if (faceHold) holdEmo = e;
  setEmo(e, ms);
  if (t.length()) say(t.c_str(), ms);
  sendOk();
}

void hBright() {
  webKeep();
  bright = constrain(web.arg("v").toInt(), 0, 100);
  previewB = 255;
  brightApply(false);
  if (web.hasArg("save")) saveState();
  else scheduleSave(3000UL);
  sendOk();
}

void hDim() {
  webKeep();
  int lvl = constrain(web.arg("lvl").toInt(), 0, 100);
  if (web.hasArg("p")) {
    previewB = lvl;
    previewUntil = millis() + 4000;
    brightApply(false);
    sendOk();
    return;
  }
  autoDim = web.arg("en").toInt() ? 1 : 0;
  dimFromM = parseHM(web.arg("from"), dimFromM);
  dimToM = parseHM(web.arg("to"), dimToM);
  dimLvl = lvl;
  previewB = 255;
  brightApply(false);
  saveState();
  sendOk();
}

void hShow() {
  webKeep();
  String a = web.arg("a");
  int v = web.arg("v").toInt();
  if (a == "start") {
    wakeUp();
    faceHold = false;
    screen = S_SHOW;
    showStart();
  } else if (a == "stop") {
    if (screen == S_SHOW) screen = S_HOME;
  } else if (a == "next") {
    if (screen == S_SHOW) showAdvance();
  } else if (a == "rand") {
    showRandom = v != 0;
  } else if (a == "pause") {
    showPaused = v != 0;
  }
  sendOk();
}

void hRoll() {
  webKeep();
  wakeUp();
  screen = S_RAND;
  rollDice((uint8_t)constrain(web.arg("s").toInt(), 2, 100));
  String r = F("{\"v\":");
  r += (int)rndVal;
  r += '}';
  sendJ(r);
}

// Countdown target. Empty date clears it. Day of month is validated against the real month length.
void hCD() {
  webKeep();
  String d = web.arg("cdd");
  int y = 0, m = 0, dd = 0;
  if (d.length() == 0) {
    cdTarget = 0;
    cdName[0] = 0;
  } else if (sscanf(d.c_str(), "%d-%d-%d", &y, &m, &dd) == 3 && y >= 2000 && y <= 2100 &&
             m >= 1 && m <= 12 && dd >= 1 && dd <= monthDays(y, m)) {
    cdTarget = (uint32_t)daysFromCivil(y, m, dd) * 86400UL;
    webText(web.arg("cdn"), cdName, sizeof cdName);
  } else {
    sendErr();
    return;
  }
  saveState();
  sendOk();
}

// ======================= menu, keys, games =======================
void hMenu() {
  webKeep();
  int i = web.arg("i").toInt();
  if (i >= 0 && i < MENU_N) launchItem((uint8_t)i);
  sendOk();
}

void hKey() {
  webKeep();
  int k = constrain(web.arg("i").toInt(), 0, 3);
  bool lg = web.arg("l").toInt() != 0;
  if (k == 3 && screen == S_PORTAL) {       // never close the Wi-Fi from the page
    sendOk();
    return;
  }
  inj[k] = lg ? 2 : 1;                      // handleInput() handles wake, long-press home and routing
  sendOk();
}

void hGame() {
  webKeep();
  wakeUp();
  String g = web.arg("g"), a = web.arg("a");
  if (g == "ttt") {
    if (a == "start") { screen = S_TTT; tttStart(); }
    else if (screen == S_TTT) {
      if (a == "left") tttCursor = (tttCursor + 8) % 9;
      else if (a == "right") tttCursor = (tttCursor + 1) % 9;
      else if (a == "up") tttCursor = (tttCursor + 6) % 9;
      else if (a == "down") tttCursor = (tttCursor + 3) % 9;
      else if (a == "move") tttMove();
      else if (a == "back") screen = S_MENU;
    }
  } else if (g == "dodge") {
    if (a == "start") { screen = S_DODGE; dodgeStart(); }
    else if (screen == S_DODGE) {
      if (a == "left" && !dodgeOver && dodgeX > 1) dodgeX--;
      else if (a == "right" && !dodgeOver && dodgeX < 14) dodgeX++;
      else if (a == "retry" && dodgeOver) dodgeStart();
      else if (a == "back") screen = S_MENU;
    }
  } else {
    sendErr();
    return;
  }
  sendOk();
}

// ======================= reminders =======================
// Parses "HH:MM" from the form; returns false when invalid.
bool parseTimeField(const String& tm, int8_t& hh, int8_t& mm) {
  int c = tm.indexOf(':');
  if (c <= 0) return false;
  hh = constrain(tm.substring(0, c).toInt(), 0, 23);
  mm = constrain(tm.substring(c + 1).toInt(), 0, 59);
  return true;
}

void hAdd() {
  webKeep();
  String t;
  {
    char tx[33];
    webText(web.arg("txt"), tx, sizeof tx);
    t = tx;
  }
  t.trim();
  int8_t hh, mm;
  if (!t.length() || !parseTimeField(web.arg("tm"), hh, mm)) { sendErr(); return; }
  for (uint8_t i = 0; i < MAX_NOTES; i++) {
    if (notes[i].used) continue;
    memset(&notes[i], 0, sizeof(Note));
    t.toCharArray(notes[i].text, sizeof notes[i].text);
    notes[i].hh = hh;
    notes[i].mm = mm;
    notes[i].en = !web.hasArg("auto") || web.arg("auto").toInt() != 0;
    notes[i].priority = constrain(web.arg("pri").toInt(), 0, 2);
    notes[i].repeatMin = constrain(web.arg("rep").length() ? web.arg("rep").toInt() : 5, 1, 60);
    notes[i].daily = !web.hasArg("daily") || web.arg("daily").toInt() != 0;
    notes[i].used = true;
    notes[i].lastFireDay = 0;
    notes[i].ackDay = 0;
    saveState();
    sendOk();
    return;
  }
  sendErr();   // all slots used
}

void hEdit() {
  webKeep();
  int i = web.arg("i").toInt();
  if (i < 0 || i >= MAX_NOTES || !notes[i].used) { sendErr(); return; }
  char tx[33];
  webText(web.arg("txt"), tx, sizeof tx);
  String t(tx);
  t.trim();
  int8_t hh, mm;
  if (!t.length() || !parseTimeField(web.arg("tm"), hh, mm)) { sendErr(); return; }
  memset(notes[i].text, 0, sizeof notes[i].text);
  t.toCharArray(notes[i].text, sizeof notes[i].text);
  notes[i].hh = hh;
  notes[i].mm = mm;
  notes[i].priority = constrain(web.arg("pri").toInt(), 0, 2);
  notes[i].repeatMin = constrain(web.arg("rep").toInt(), 1, 60);
  notes[i].daily = web.arg("daily").toInt() != 0;
  notes[i].en = !web.hasArg("auto") || web.arg("auto").toInt() != 0;
  notes[i].lastFireDay = 0;
  notes[i].ackDay = 0;
  if (activeNote == i) { activeNote = -1; noteAlertVisible = false; if (screen == S_ALERT) screen = S_HOME; }
  if (pendingNote == i) pendingNote = -1;
  saveState();
  sendOk();
}

void hNote() {
  webKeep();
  wakeUp();
  String a = web.arg("a");
  int i = web.arg("i").toInt();
  if (a == "show" && i >= 0 && i < MAX_NOTES && notes[i].used) {
    strlcpy(alertTxt, notes[i].text, sizeof alertTxt);
    activeNote = i;
    activeNoteDay = notes[i].lastFireDay;
    noteAlertVisible = true;
    noteReturnScreen = S_HOME;
    screen = S_ALERT;
    ledFlash(3000);
    sendOk();
    return;
  }
  if (a == "ack") {
    reminderAcknowledge();
    sendOk();
    return;
  }
  if (a == "done" && i >= 0 && i < MAX_NOTES && notes[i].used) {
    notes[i].en = false;
    notes[i].ackDay = notes[i].lastFireDay;
    if (activeNote == i) { activeNote = -1; noteAlertVisible = false; if (screen == S_ALERT) screen = S_HOME; }
    saveState();
    sendOk();
    return;
  }
  sendErr();
}

void hTog() {
  webKeep();
  int i = web.arg("i").toInt();
  if (i >= 0 && i < MAX_NOTES && notes[i].used) {
    notes[i].en = !notes[i].en;
    if (!notes[i].en) {
      notes[i].ackDay = notes[i].lastFireDay;
      if (activeNote == i) { activeNote = -1; noteAlertVisible = false; if (screen == S_ALERT) screen = S_HOME; }
    }
    saveState();
  }
  sendOk();
}

void hDel() {
  webKeep();
  int i = web.arg("i").toInt();
  if (i >= 0 && i < MAX_NOTES && notes[i].used) {
    notes[i].used = false;
    if (pendingNote == i) pendingNote = -1;
    if (activeNote == i) { activeNote = -1; noteAlertVisible = false; if (screen == S_ALERT) screen = S_HOME; }
    saveState();
  }
  sendOk();
}

// ======================= cat mode, settings, clock, Wi-Fi =======================
void hCat() {
  webKeep();
  if (web.hasArg("on")) catModeOn = web.arg("on").toInt() != 0;
  if (web.hasArg("schedule")) scheduleSleepOn = web.arg("schedule").toInt() != 0;
  if ((!scheduleSleepOn || !catModeOn) && scheduleSleeping) {
    scheduleSleeping = false;
    if (sleeping) wakeUp();
  }
  if (web.hasArg("bed")) bedtimeMin = constrain(web.arg("bed").toInt(), 0, 1439);
  if (web.hasArg("wake")) wakeTimeMin = constrain(web.arg("wake").toInt(), 0, 1439);
  if (web.hasArg("mood")) {
    catMood = constrain(web.arg("mood").toInt(), 0, 19);
    static const Emo em[20] = { E_HAPPY, E_SLEEPY, E_CURIOUS, E_ANNOYED, E_EXCITED, E_SAD, E_EXCITED, E_MISCHIEF,
                                E_SURPRISED, E_WINK, E_DIZZY, E_HAPPY, E_SLEEPY, E_ANNOYED, E_HAPPY, E_SLEEPY,
                                E_NEUTRAL, E_LOVE, E_SURPRISED, E_DIZZY };
    setEmo(em[catMood], 5000);
  }
  saveState();
  sendOk();
}

void hSave() {
  webKeep();
  char tmp[13];
  webText(web.arg("name"), tmp, sizeof tmp);
  if (tmp[0]) strlcpy(cfg.name, tmp, sizeof cfg.name);
  const char* K[] = { "sar", "mis", "frq" };
  for (uint8_t i = 0; i < 3; i++)
    if (web.hasArg(K[i])) prmSet(PRM[prmFind(K[i])], web.arg(K[i]).toInt());
  saveState();
  sendOk();
}

void hTime() {
  webKeep();
  uint32_t t = strtoul(web.arg("t").c_str(), 0, 10);
  if (t <= 1700000000UL) { sendErr(); return; }
  clkBase = t;
  clkMs = millis();
  clkValid = true;
  clkOk = true;
  saveState();
  sendOk();
}

void hWifi() {
  webKeep();
  char s[33];
  webText(web.arg("ssid"), s, sizeof s);
  strlcpy(stSsid, s, sizeof stSsid);
  String p = web.arg("pass");
  if (p.length()) {                          // blank keeps the saved password
    char pw[65];
    webText(p, pw, sizeof pw);
    strlcpy(stPass, pw, sizeof stPass);
  }
  tzMin = constrain(web.arg("tz").toInt(), -720, 840);
  saveState();
  sendOk();
}

void hReset() {
  web.send(200, "application/json", F("{}"));
  delay(300);
  factoryReset();
}

// Any numeric setting from the table (face, power, preferences, mood ...).
void hCfg() {
  webKeep();
  for (uint8_t i = 0; i < PRM_N; i++)
    if (web.hasArg(PRM[i].k)) prmSet(PRM[i], web.arg(PRM[i].k).toInt());
  applySettings();
  if (!pomoRun && (web.hasArg("pmw") || web.hasArg("pmb")))
    pomoLeft = pomoBreak ? POMO_BREAK_MS : POMO_WORK_MS;
  if (web.hasArg("live")) scheduleSave(3000UL);   // slider drags: one flash write later
  else saveState();
  sendOk();
}

void hAdapt() {
  webKeep();
  adaptiveOn = web.arg("on").toInt() != 0;
  adaptStrength = constrain(web.arg("strength").toInt(), 1, 10);
  saveState();
  sendOk();
}

void hPomo() {
  webKeep();
  String a = web.arg("a");
  if (a == "toggle") pomoToggle();
  else if (a == "reset") pomoReset();
  else if (a == "mode") pomoMode();
  sendOk();
}

void hSw() {
  webKeep();
  String a = web.arg("a");
  if (a == "toggle") swToggle();
  else if (a == "lap") swLapOrReset();
  sendOk();
}

// ======================= actions =======================
void otaProgress(size_t done, size_t total) {
  static uint8_t last = 255;
  uint8_t pc = total ? (uint8_t)(done * 100UL / total) : 0;
  if (pc / 5 == last / 5 && pc != 100) return;
  last = pc;
  display.clearDisplay();
  hdr("FIRMWARE UPDATE");
  center("Do not power off", 22, 1);
  display.drawRect(14, 38, 100, 10, WHITE);
  display.fillRect(16, 40, pc * 96 / 100, 6, WHITE);
  display.display();
}

void hAct() {
  webKeep();
  String a = web.arg("a");
  int v = web.arg("v").toInt();
  if (a == "led") {
    if (v == 2) ledFlash(3000);
    else ledMode = v ? 1 : 0;
  } else if (a == "sleep") {
    screen = S_HOME;
    goSleep();
  } else if (a == "wake") {
    if (sleeping) wakeWithGreeting();
  } else if (a == "stopwifi") {
    sendOk();
    portalEnd = millis();                    // portalUpdate() closes it after this reply
    return;
  } else if (a == "reboot") {
    saveState();
    sendOk();
    delay(300);
    ESP.restart();
    return;
  } else if (a == "prep") {                  // just before a firmware upload
    saveState();
    wakeUp();
    display.clearDisplay();
    hdr("FIRMWARE UPDATE");
    center("Waiting for file...", 26, 1);
    display.display();
  }
  sendOk();
}

// ======================= custom animation storage =======================
bool loadCustomAnimation() {
  const char* paths[] = { "/anim.dat", "/anim.bak", "/anim.tmp" };
  for (uint8_t p = 0; p < 3; p++) {
    File f = LittleFS.open(paths[p], "r");
    if (!f) continue;
    uint8_t count = (uint8_t)f.read();
    bool valid = count >= 1 && count <= 4 && f.read((uint8_t*)customFrames, count * 16) == count * 16;
    f.close();
    if (valid) {
      customFrameCount = count;
      return true;
    }
  }
  customFrameCount = 0;
  return false;
}

void hAnimGet() {
  if (!customFrameCount) loadCustomAnimation();
  String out = "{\"n\":" + String(customFrameCount) + ",\"data\":\"";
  static const char H[] = "0123456789abcdef";
  for (uint8_t f = 0; f < customFrameCount; f++)
    for (uint8_t b = 0; b < 16; b++) {
      uint8_t v = customFrames[f][b];
      out += H[v >> 4];
      out += H[v & 15];
    }
  out += "\"}";
  sendJ(out);
}

void hAnim() {
  webKeep();
  String action = web.arg("a");
  if (action == "save") {
    String hex = web.arg("data");
    int count = constrain(web.arg("n").toInt(), 1, 4);
    if (hex.length() != (unsigned)(count * 32)) { sendErr(); return; }
    uint8_t tmp[4][16];
    memset(tmp, 0, sizeof tmp);
    for (int i = 0; i < count * 16; i++) {
      char pair[3] = { hex[i * 2], hex[i * 2 + 1], 0 };
      char* endp = 0;
      long v = strtol(pair, &endp, 16);
      if (!endp || *endp) { sendErr(); return; }
      tmp[i / 16][i % 16] = (uint8_t)v;
    }
    File f = LittleFS.open("/anim.tmp", "w");
    if (!f) { sendErr(); return; }
    f.write((uint8_t)count);
    f.write((const uint8_t*)tmp, count * 16);
    f.flush();
    f.close();
    File verify = LittleFS.open("/anim.tmp", "r");
    bool valid = verify && verify.size() == (size_t)(1 + count * 16) && verify.read() == count;
    if (verify) verify.close();
    if (!valid) { LittleFS.remove("/anim.tmp"); sendErr(); return; }
    LittleFS.remove("/anim.bak");
    bool hadAnim = LittleFS.exists("/anim.dat");
    if (hadAnim && !LittleFS.rename("/anim.dat", "/anim.bak")) { sendErr(); return; }
    if (!LittleFS.rename("/anim.tmp", "/anim.dat")) {
      if (hadAnim) LittleFS.rename("/anim.bak", "/anim.dat");
      sendErr();
      return;
    }
    LittleFS.remove("/anim.bak");
    memcpy(customFrames, tmp, sizeof customFrames);
    customFrameCount = count;
    sendOk();
    return;
  }
  if (action == "play") {
    if (!customFrameCount) loadCustomAnimation();
    if (!customFrameCount) { sendErr(); return; }
    customFrameMs = constrain(web.arg("ms").toInt() ? web.arg("ms").toInt() : 220, 80, 800);
    customAnimPlaying = true;
    customFrameIndex = 0;
    customFrameAt = millis() + customFrameMs;
    wakeUp();
    screen = S_CUSTOM;
  } else if (action == "stop") {
    customAnimPlaying = false;
    screen = S_HOME;
  } else {
    sendErr();
    return;
  }
  sendOk();
}

// ======================= OTA firmware upload =======================
void handleOtaUploadFinish() {
  bool ok = otaStarted && !Update.hasError();
  web.sendHeader("Connection", "close");
  web.send(200, "application/json",
           ok ? F("{\"ok\":1,\"message\":\"Firmware written. Restarting.\"}")
              : F("{\"ok\":0,\"message\":\"Update failed. Check the selected firmware and available flash space.\"}"));
  if (ok) {
    delay(700);
    ESP.restart();
  }
}

void handleOtaUploadChunk() {
  if (!web.authenticate("pico", AP_PASS)) return;
  HTTPUpload& upload = web.upload();
  if (upload.status == UPLOAD_FILE_START) {
    saveState();
    wakeUp();
    customAnimPlaying = false;
    String firmwareName = upload.filename;
    firmwareName.toLowerCase();
    otaStarted = false;
    if (!firmwareName.endsWith(".bin")) return;
    uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    otaStarted = Update.begin(maxSketchSpace, U_FLASH);
    if (!otaStarted) Update.printError(Serial);
    otaProgress(0, 100);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (otaStarted && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      otaStarted = false;
      Update.printError(Serial);
    }
    yield();
  } else if (upload.status == UPLOAD_FILE_END) {
    if (otaStarted && !Update.end(true)) {
      otaStarted = false;
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    otaStarted = false;
  }
  yield();
}

// ======================= route table =======================
// Called once from setup(), before LittleFS and the portal.
void registerWebRoutes() {
  web.on("/", HTTP_GET, pageRoot);
  web.on("/api/s", HTTP_GET, hApiS);
  web.on("/api/screen", HTTP_GET, hScreen);
  web.on("/face", HTTP_POST, hFace);
  web.on("/say", HTTP_POST, hSay);
  web.on("/bright", HTTP_POST, hBright);
  web.on("/dim", HTTP_POST, hDim);
  web.on("/show", HTTP_POST, hShow);
  web.on("/roll", HTTP_POST, hRoll);
  web.on("/cd", HTTP_POST, hCD);
  web.on("/key", HTTP_POST, hKey);
  web.on("/menu", HTTP_POST, hMenu);
  web.on("/add", HTTP_POST, hAdd);
  web.on("/edit", HTTP_POST, hEdit);
  web.on("/note", HTTP_POST, hNote);
  web.on("/cat", HTTP_POST, hCat);
  web.on("/tog", HTTP_POST, hTog);
  web.on("/del", HTTP_POST, hDel);
  web.on("/save", HTTP_POST, hSave);
  web.on("/time", HTTP_POST, hTime);
  web.on("/wifi", HTTP_POST, hWifi);
  web.on("/reset", HTTP_POST, hReset);
  web.on("/cfg", HTTP_POST, hCfg);
  web.on("/pomo", HTTP_POST, hPomo);
  web.on("/sw", HTTP_POST, hSw);
  web.on("/act", HTTP_POST, hAct);
  web.on("/game", HTTP_POST, hGame);
  web.on("/anim", HTTP_GET, hAnimGet);
  web.on("/anim", HTTP_POST, hAnim);
  web.on("/adapt", HTTP_POST, hAdapt);
  web.on("/utility", HTTP_POST, hUtility);
  web.on("/qr", HTTP_GET, hQRPreview);
  web.on("/update", HTTP_POST, []() {
    if (!web.authenticate("pico", AP_PASS)) { web.requestAuthentication(); return; }
    handleOtaUploadFinish();
  }, handleOtaUploadChunk);
  web.onNotFound(hCatch);
}
