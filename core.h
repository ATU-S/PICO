#pragma once
// PICO 3.3 core: types, globals, settings table, persistence, clock, buttons, LED, battery sampling.
// Included by PICO_3_3.ino. Module order: config.h, core.h, pet.h, games.h, tools.h, ui.h,
// power.h, input.h, web.h, webui.h. Functions used before their module is included are declared below.

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <Updater.h>
#include <time.h>
#include <math.h>
#include <qrcode.h>  // Arduino library "QRCode" by ricmoo
extern "C" {
#include "user_interface.h"
#include "gpio.h"
}

#define WHITE SH110X_WHITE
#define BLACK SH110X_BLACK

#define RTC_MAGIC 0x50494343UL
#define SLEEP_MAX_S 3900U            // ESP8266 single deep sleep max is about 4294 s
#define PICO_VERSION "3.3.0"
#define POMO_WORK_MS ((uint32_t)pomoWorkMin * 60000UL)
#define POMO_BREAK_MS ((uint32_t)pomoBreakMin * 60000UL)
#define STATE_BUF 2048

// ======================= types =======================
enum Emo : uint8_t { E_NEUTRAL, E_HAPPY, E_CURIOUS, E_SLEEPY, E_ANNOYED, E_MISCHIEF,
                     E_EXCITED, E_SAD, E_SURPRISED, E_LOVE, E_WINK, E_DIZZY };

enum Scr : uint8_t { S_HOME, S_MENU, S_REACT, S_MEM, S_STATUS, S_CLOCK, S_STOPW, S_NOTES,
                     S_NOTE_VIEW, S_PORTAL, S_ALERT, S_CONFIRM, S_SNAKE, S_PONG, S_SHOW, S_POMO,
                     S_RAND, S_CD, S_TTT, S_DODGE, S_CUSTOM, S_DASH, S_CALENDAR, S_SYS_DASH,
                     S_TEXT, S_EXAM, S_QR };

struct Note {
  char text[33];
  int8_t hh, mm;
  uint8_t priority, repeatMin;
  bool en, used, daily;
  uint32_t lastFireDay, ackDay;
};

struct Cfg {
  char name[13];
  uint8_t sarcasm, mischief, freq;
};

struct Btn {
  uint8_t pin;
  bool raw, stable, longSent;
  uint32_t chg, down;
};

// Numeric settings table: drives load, save, /cfg and the web page.
struct Prm {
  const char* k;
  void* p;
  uint8_t sz;   // 1 or 2 bytes
  uint16_t lo, hi;
};

struct RtcBlk {
  uint32_t magic, slept, setFlag;
};

struct FacePose {
  float ewL, ewR, ehL, ehR, dy, tlL, tlR, lf, mw, mc, mo, ch, cut, wv;
};

struct Part {
  float x, y, vx, vy;
  uint8_t kind;   // 0 spark, 1 drop, 2 heart, 3 '!', 4 '?'
  uint16_t life;
};

// ======================= objects =======================
Adafruit_SH1106G display(128, 64, &Wire, -1);
ESP8266WebServer web(80);
DNSServer dns;

// ======================= globals =======================
Cfg cfg = { "PICO", 70, 75, 60 };
Note notes[MAX_NOTES];
uint8_t happy = 65, annoy = 10, curio = 55, energy = 80, frnd = 20, misch = 50;
uint16_t reactBest = 0, memBest = 0, snakeBest = 0, pongWins = 0, tttWins = 0, dodgeBest = 0;
uint32_t gamesPlayed = 0, pokes = 0;

Scr screen = S_HOME;
Emo emo = E_NEUTRAL;
uint32_t emoUntil = 0, lastAct = 0, nextEvent = 0, nextSave = 0;
uint32_t nextBlink = 0, nextLook = 0, blinkStart = 0, lastDraw = 0, pressWin = 0;
bool sleeping = false, blinking = false, dirty = false, msgOn = false, oledOn = true;
int lookX = 0, lookTarget = 0, gSc = 100, gCy = 28;
char msgBuf[64];
char gameMsg[64];          // result text shown on game over screens
uint32_t msgUntil = 0;
uint8_t pressCnt = 0, ledMode = 0;     // ledMode: 0 off, 1 on, 2 blink
uint32_t ledUntil = 0;

// Wi-Fi setup portal (AP is on only while open)
bool portalOn = false;
uint32_t portalEnd = 0;

// clock: clkValid = time base known; clkOk = time trustworthy (set since power-on or kept over timer sleep)
uint32_t clkBase = 0, clkMs = 0;
bool clkValid = false, clkOk = false;

Btn btn[4];
uint8_t ev[4];
bool dn[4];
uint8_t inj[4];          // presses sent from the web page
uint32_t injHold[4];

// battery
uint16_t batMv = 0;
uint8_t batPct = 0;
bool batValid = false, batLow = false;
uint8_t batCritCount = 0;
uint32_t batNextRead = 0, batBannerUntil = 0, batRemindAt = 0;

// menu and notifications
uint8_t menuSel = 0, menuGroupSel = 0, menuItemSel = 0, noteSel = 0, statPage = 0;
bool menuInGroup = false;
int8_t pendingNote = -1, activeNote = -1;
char alertTxt[65];
uint32_t alertEnd = 0, noteRepeatAt = 0, activeNoteDay = 0;
Scr noteReturnScreen = S_HOME;
bool noteAlertVisible = false;

// stopwatch
bool swRun = false;
uint32_t swStart = 0, swAcc = 0, swLap = 0;

// pomodoro, dice, countdown
bool pomoRun = false, pomoBreak = false;
uint32_t pomoLeft = 25UL * 60000UL, pomoEnd = 0;   // default 25 min; set from pomoWorkMin in setup()
uint8_t rndVal = 0, rndMax = 0;
bool rndSpin = false;
uint32_t rndEnd = 0;
uint32_t cdTarget = 0;   // local midnight of target day, seconds since 1970 (clock time)
char cdName[13] = "";

// desk utilities
char boardText[65] = "Hello from PICO!";
char examName[17] = "Exam";
int32_t examDay = 0;
char qrText[54] = "";
int16_t calendarYear = 2026;
uint8_t calendarMonth = 1;
QRCode qrCode;
uint8_t qrBuffer[106];      // qrcode_getBufferSize(3): 106 bytes
bool qrReady = false;
uint8_t qrVersion = 3;
uint8_t homeWidget = 0;     // 0 face, 1 clock, 2 system, 3 exam
uint8_t homeRotateMask = 0x0F;
uint16_t homeRotateSeconds = 8;
uint32_t homeRotateAt = 0;

// adaptive personality (aggregate traits only)
bool adaptiveOn = true;
uint8_t adaptStrength = 5;

// cat mode
bool catModeOn = true, chaosOn = false, scheduleSleepOn = true, scheduleSleeping = false;
uint8_t catMood = 0;
uint32_t chaosUntil = 0, chaosFrameAt = 0, catMoodUntil = 0;
uint8_t chaosFrame = 0;
uint16_t bedtimeMin = 22 * 60, wakeTimeMin = 7 * 60;
uint32_t sleepSince = 0;

// emotion show
uint8_t showIdx = 0;
bool showRandom = false, showPaused = false;
uint32_t showNext = 0;

// faces and drawing
FacePose curP, tgtP;
Part parts[6];
uint32_t nextFx = 0;
bool faceHold = false;
uint8_t holdEmo = 0;
uint8_t previewB = 255;
uint32_t previewUntil = 0;

// custom animation
uint8_t customFrames[4][16];
uint8_t customFrameCount = 0, customFrameIndex = 0;
bool customAnimPlaying = false, otaStarted = false;
uint32_t customFrameAt = 0;
uint16_t customFrameMs = 220;

// Tic-tac-toe and Dodge
uint8_t ttt[9] = { 0 }, tttCursor = 4, tttTurn = 1, tttResult = 0;
uint8_t dodgeX = 7, dodgeObsX[4] = { 2, 6, 10, 13 }, dodgeObsY[4] = { 0, 2, 4, 6 };
uint16_t dodgeScore = 0;
bool dodgeOver = false;
uint32_t dodgeNext = 0, dodgeStepStart = 0;

// reaction, memory, snake, pong state (games.h)
uint8_t rState = 0;
uint32_t rT = 0, rGo = 0, rMs = 0, gLock = 0;
uint8_t seq[20], mLen = 1, mShowI = 0, mIn = 0, mPhase = 0;
int8_t mLit = -1;
bool mOn = false;
uint32_t mT = 0, mLitUntil = 0;
uint8_t sx[100], sy[100], sLen = 3, sDir = 1, sNextDir = 1, sfx = 0, sfy = 0;
bool sOver = false;
uint32_t sNext = 0;
int pY = 24, aY = 24, bx = 62, by = 30, pvx = 2, pvy = 1;
uint8_t pS = 0, aS = 0;
bool pOver = false;
uint32_t pNext = 0, pPause = 0;

// settings (persisted; web and OLED edit them)
uint8_t bright = 100, autoDim = 0, dimLvl = 15, invertOn = 0, clk12 = 0;
uint16_t dimFromM = 22 * 60, dimToM = 7 * 60;
uint8_t pomoWorkMin = 25, pomoBreakMin = 5, showSecs = 3, gameLvl = 1;
uint8_t napOn = NAP_ENABLED ? 1 : 0, napSliceS = NAP_SLICE_MS / 1000UL;
uint16_t napAfterS = NAP_AFTER_MS / 1000UL, deepAfterMin = DEEP_AFTER_MS / 60000UL, idleSleepS = 300;
uint8_t fShape = 0, fSize = 100, fBrows = 1, fMouth = 1, fCheeks = 1, fParts = 1, fLook = 1, fGlint = 1;
uint8_t lastContrast = 0xFF;
char stSsid[33] = ST_SSID, stPass[65] = ST_PASS;
int16_t tzMin = TZ_OFFSET_SEC / 60;

// ======================= settings table =======================
const Prm PRM[] = {
  { "sar", &cfg.sarcasm, 1, 0, 100 },   { "mis", &cfg.mischief, 1, 0, 100 },
  { "frq", &cfg.freq, 1, 1, 100 },      { "hap", &happy, 1, 0, 100 },
  { "ann", &annoy, 1, 0, 100 },         { "cur", &curio, 1, 0, 100 },
  { "ene", &energy, 1, 0, 100 },        { "fri", &frnd, 1, 0, 100 },
  { "msc", &misch, 1, 0, 100 },         { "bri", &bright, 1, 0, 100 },
  { "dimEn", &autoDim, 1, 0, 1 },       { "dimLvl", &dimLvl, 1, 0, 100 },
  { "dfm", &dimFromM, 2, 0, 1439 },     { "dtm", &dimToM, 2, 0, 1439 },
  { "inv", &invertOn, 1, 0, 1 },        { "c12", &clk12, 1, 0, 1 },
  { "pmw", &pomoWorkMin, 1, 1, 120 },   { "pmb", &pomoBreakMin, 1, 1, 60 },
  { "shs", &showSecs, 1, 1, 30 },       { "gl", &gameLvl, 1, 0, 2 },
  { "nap", &napOn, 1, 0, 1 },           { "nps", &napAfterS, 2, 3, 600 },
  { "nsl", &napSliceS, 1, 5, 120 },     { "dpm", &deepAfterMin, 2, 0, 1440 },
  { "idl", &idleSleepS, 2, 30, 3600 },  { "fsh", &fShape, 1, 0, 2 },
  { "fsz", &fSize, 1, 70, 120 },        { "fbr", &fBrows, 1, 0, 1 },
  { "fmo", &fMouth, 1, 0, 1 },          { "fch", &fCheeks, 1, 0, 1 },
  { "fpt", &fParts, 1, 0, 1 },          { "flk", &fLook, 1, 0, 1 },
  { "fgl", &fGlint, 1, 0, 1 },          { "as", &adaptStrength, 1, 1, 10 },
  { "cat", &catModeOn, 1, 0, 1 },       { "sm", &scheduleSleepOn, 1, 0, 1 },
  { "bt", &bedtimeMin, 2, 0, 1439 },    { "wt", &wakeTimeMin, 2, 0, 1439 },
  { "homeMask", &homeRotateMask, 1, 1, 15 }, { "homeSecs", &homeRotateSeconds, 2, 3, 60 },
};
const uint8_t PRM_N = sizeof PRM / sizeof PRM[0];

long prmGet(const Prm& m) {
  if (m.sz == 2) return (long)*(uint16_t*)m.p;
  return (long)*(uint8_t*)m.p;
}
void prmSet(const Prm& m, long v) {
  if (v < (long)m.lo) v = m.lo;
  if (v > (long)m.hi) v = m.hi;
  if (m.sz == 2) *(uint16_t*)m.p = (uint16_t)v;
  else *(uint8_t*)m.p = (uint8_t)v;
}
int prmFind(const char* k) {
  for (uint8_t i = 0; i < PRM_N; i++)
    if (strcmp(PRM[i].k, k) == 0) return i;
  return -1;
}

// ======================= generic helpers =======================
inline bool due(uint32_t t) {
  return (int32_t)(millis() - t) >= 0;
}
void touch() {
  lastAct = millis();
}
void say(const char* t, uint32_t ms) {
  strlcpy(msgBuf, t, sizeof msgBuf);
  msgUntil = millis() + ms;
  msgOn = true;
}
void setEmo(Emo e, uint32_t ms) {
  emo = e;
  emoUntil = millis() + ms;
}
void bump(uint8_t& v, int d) {
  int x = (int)v + d;
  v = x < 0 ? 0 : (x > 100 ? 100 : x);
}
// Strip characters that would corrupt the line-based state file.
void cleanField(char* s) {
  for (; *s; s++)
    if (*s == '|' || *s == '\n' || *s == '\r' || *s == '=') *s = ' ';
}
// Random element of a C array (safe for any element type).
template <typename T, size_t N>
const T& pickOf(const T (&a)[N]) {
  return a[random((long)N)];
}
#define PICK(a) pickOf(a)

// ======================= clock (no RTC: set from phone or NTP) =======================
uint32_t nowSecs() {
  return clkBase + (millis() - clkMs) / 1000UL;
}
void clockTick() {
  uint32_t d = millis() - clkMs;
  if (d >= 3600000UL) {
    uint32_t s = d / 1000UL;
    clkBase += s;
    clkMs += s * 1000UL;
  }
}
// Days since 1970-01-01 (proleptic Gregorian).
int32_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  int32_t era = (y >= 0 ? y : y - 399) / 400;
  uint32_t yoe = (uint32_t)(y - era * 400);
  uint32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}
void civil(uint32_t t, int& y, int& m, int& d, int& hh, int& mi, int& ss, int& wd) {
  uint32_t days = t / 86400UL, rem = t % 86400UL;
  hh = rem / 3600;
  mi = (rem % 3600) / 60;
  ss = rem % 60;
  wd = (days + 4) % 7;
  int32_t z = (int32_t)days + 719468, era = z / 146097;
  uint32_t doe = z - era * 146097;
  uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int)yoe + era * 400;
  uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  uint32_t mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  if (m <= 2) y++;
}
int monthDays(int y, int m) {
  static const uint8_t md[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
  return md[m - 1] + (m == 2 && leap ? 1 : 0);
}
const char* const DN[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
const char* const MN[] = { "", "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

// ======================= persistence (LittleFS, atomic) =======================
// Splits s in place at '|' into up to max fields. Returns count.
uint8_t splitPipe(char* s, char* fields[], uint8_t max) {
  uint8_t n = 0;
  fields[n++] = s;
  for (char* p = s; *p && n < max; p++) {
    if (*p == '|') {
      *p = 0;
      fields[n++] = p + 1;
    }
  }
  return n;
}

void parseNoteLine(uint8_t idx, char* v) {
  char* f[8];
  if (idx >= MAX_NOTES) return;
  uint8_t n = splitPipe(v, f, 8);
  if (n < 5) return;
  Note& nt = notes[idx];
  memset(&nt, 0, sizeof nt);
  strlcpy(nt.text, f[0], sizeof nt.text);
  nt.hh = constrain(atoi(f[1]), 0, 23);
  nt.mm = constrain(atoi(f[2]), 0, 59);
  nt.en = atoi(f[3]) != 0;
  nt.priority = constrain(atoi(f[4]), 0, 2);
  nt.repeatMin = n > 5 ? constrain(atoi(f[5]), 1, 60) : 5;
  nt.daily = n > 6 ? atoi(f[6]) != 0 : true;
  nt.lastFireDay = n > 7 ? strtoul(f[7], 0, 10) : 0;
  nt.ackDay = n > 8 ? strtoul(f[8], 0, 10) : 0;
  nt.used = true;
}

void parseStateLine(char* line) {
  char* eq = strchr(line, '=');
  if (!eq) return;
  *eq = 0;
  const char* k = line;
  char* v = eq + 1;
  if (strcmp(k, "name") == 0) {
    if (*v) strlcpy(cfg.name, v, sizeof cfg.name);
  } else if (strcmp(k, "tz") == 0) tzMin = constrain(atol(v), -720, 840);
  else if (strcmp(k, "wss") == 0) strlcpy(stSsid, v, sizeof stSsid);
  else if (strcmp(k, "wpw") == 0) strlcpy(stPass, v, sizeof stPass);
  else if (strcmp(k, "rb") == 0) reactBest = constrain(atol(v), 0, 65535);
  else if (strcmp(k, "mb") == 0) memBest = constrain(atol(v), 0, 20);
  else if (strcmp(k, "sb") == 0) snakeBest = constrain(atol(v), 0, 65535);
  else if (strcmp(k, "pw") == 0) pongWins = constrain(atol(v), 0, 65535);
  else if (strcmp(k, "tw") == 0) tttWins = constrain(atol(v), 0, 65535);
  else if (strcmp(k, "db") == 0) dodgeBest = constrain(atol(v), 0, 65535);
  else if (strcmp(k, "cdt") == 0) cdTarget = strtoul(v, 0, 10);
  else if (strcmp(k, "cdn") == 0) strlcpy(cdName, v, sizeof cdName);
  else if (strcmp(k, "gp") == 0) gamesPlayed = strtoul(v, 0, 10);
  else if (strcmp(k, "pk") == 0) pokes = strtoul(v, 0, 10);
  else if (strcmp(k, "ad") == 0) adaptiveOn = atoi(v) != 0;
  else if (strcmp(k, "board") == 0) strlcpy(boardText, v, sizeof boardText);
  else if (strcmp(k, "examN") == 0) strlcpy(examName, v, sizeof examName);
  else if (strcmp(k, "examD") == 0) examDay = strtol(v, 0, 10);
  else if (strcmp(k, "qr") == 0) strlcpy(qrText, v, sizeof qrText);
  else if (strcmp(k, "clk") == 0) {
    uint32_t c = strtoul(v, 0, 10);
    if (c > 1700000000UL) {
      clkBase = c;
      clkMs = millis();
      clkValid = true;
    }
  } else if (k[0] == 'n' && k[1] >= '0' && k[1] <= '9') {
    parseNoteLine(atoi(k + 1), v);
  } else {
    int i = prmFind(k);
    if (i >= 0) prmSet(PRM[i], atol(v));
  }
}

// Reads a state file. Returns true only if it is complete (ends with the end marker).
bool loadStateFile(const char* path) {
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  static char buf[STATE_BUF];
  size_t n = f.readBytes(buf, sizeof buf - 1);
  f.close();
  buf[n] = 0;
  if (!strstr(buf, "\nend=1")) return false;
  char* line = buf;
  while (line && *line) {
    char* nl = strchr(line, '\n');
    if (nl) *nl = 0;
    parseStateLine(line);
    line = nl ? nl + 1 : nullptr;
  }
  return true;
}

void loadState() {
  if (!loadStateFile("/state.txt"))
    if (!loadStateFile("/state.bak")) loadStateFile("/s.tmp");
  if (clkValid) clkOk = false;   // time since power-on is unknown until the phone or NTP sets it
}

// Writes the full state atomically: temp file, verify, keep backup, promote.
void saveState() {
  static char out[STATE_BUF];
  int n = 0;
  n += snprintf(out + n, sizeof out - n, "v=3\nname=%s\n", cfg.name);
  for (uint8_t i = 0; i < PRM_N; i++) n += snprintf(out + n, sizeof out - n, "%s=%ld\n", PRM[i].k, prmGet(PRM[i]));
  n += snprintf(out + n, sizeof out - n, "tz=%d\nwss=%s\nwpw=%s\n", (int)tzMin, stSsid, stPass);
  n += snprintf(out + n, sizeof out - n, "rb=%u\nmb=%u\nsb=%u\npw=%u\ntw=%u\ndb=%u\n",
                reactBest, memBest, snakeBest, pongWins, tttWins, dodgeBest);
  n += snprintf(out + n, sizeof out - n, "cdt=%lu\ncdn=%s\n", (unsigned long)cdTarget, cdName);
  n += snprintf(out + n, sizeof out - n, "gp=%lu\npk=%lu\nad=%u\n", (unsigned long)gamesPlayed,
                (unsigned long)pokes, adaptiveOn ? 1 : 0);
  n += snprintf(out + n, sizeof out - n, "board=%s\nexamN=%s\nexamD=%ld\nqr=%s\n", boardText, examName,
                (long)examDay, qrText);
  if (clkValid) n += snprintf(out + n, sizeof out - n, "clk=%lu\n", (unsigned long)nowSecs());
  for (uint8_t i = 0; i < MAX_NOTES; i++) {
    if (!notes[i].used) continue;
    n += snprintf(out + n, sizeof out - n, "n%u=%s|%d|%d|%d|%u|%u|%u|%lu|%lu\n", i, notes[i].text,
                  notes[i].hh, notes[i].mm, notes[i].en ? 1 : 0, notes[i].priority, notes[i].repeatMin,
                  notes[i].daily ? 1 : 0, (unsigned long)notes[i].lastFireDay, (unsigned long)notes[i].ackDay);
  }
  n += snprintf(out + n, sizeof out - n, "end=1\n");
  if (n <= 0 || n >= (int)sizeof out - 1) {          // should never happen; keep last good state
    Serial.println(F("state too large; not saved"));
    return;
  }

  File f = LittleFS.open("/s.tmp", "w");
  if (!f) return;
  bool wrote = f.write((const uint8_t*)out, n) == (size_t)n;
  f.close();
  if (!wrote) { LittleFS.remove("/s.tmp"); return; }

  File check = LittleFS.open("/s.tmp", "r");
  bool valid = false;
  if (check) {
    valid = check.size() == (size_t)n;
    if (valid) {
      check.seek(n - 6);
      char tail[7] = { 0 };
      check.readBytes(tail, 6);
      valid = strcmp(tail, "end=1\n") == 0;
    }
    check.close();
  }
  if (!valid) {
    LittleFS.remove("/s.tmp");
    Serial.println(F("state verify failed; kept previous state"));
    return;
  }

  LittleFS.remove("/state.bak");
  bool hadState = LittleFS.exists("/state.txt");
  if (hadState && !LittleFS.rename("/state.txt", "/state.bak")) return;
  if (!LittleFS.rename("/s.tmp", "/state.txt")) {
    if (hadState) LittleFS.rename("/state.bak", "/state.txt");
    return;
  }
  LittleFS.remove("/state.bak");
  dirty = false;
  nextSave = millis() + 60000UL;
}

// Debounced save: writes flash once, `ms` after the last change.
void scheduleSave(uint32_t ms) {
  dirty = true;
  nextSave = millis() + ms;
}

void factoryReset() {
  LittleFS.remove("/state.txt");
  LittleFS.remove("/s.tmp");
  LittleFS.remove("/state.bak");
  LittleFS.remove("/anim.dat");
  LittleFS.remove("/anim.tmp");
  LittleFS.remove("/anim.bak");
  delay(100);
  ESP.restart();
}

// ======================= display brightness =======================
void oledPower(bool on) {
  if (on == oledOn) return;
  display.oled_command(on ? SH110X_DISPLAYON : SH110X_DISPLAYOFF);
  oledOn = on;
}
// Brightness: slider, night window (needs the clock), or a short preview from the page.
uint8_t effBright() {
  if (previewB != 255) {
    if (due(previewUntil)) previewB = 255;
    else return previewB;
  }
  uint8_t b = bright;
  if (autoDim && clkOk) {
    int y, m, d, hh, mi, ss, wd;
    civil(nowSecs(), y, m, d, hh, mi, ss, wd);
    uint16_t now = hh * 60 + mi;
    bool inWin = dimFromM == dimToM ? false
               : (dimFromM < dimToM ? (now >= dimFromM && now < dimToM) : (now >= dimFromM || now < dimToM));
    if (inWin && dimLvl < b) b = dimLvl;
  }
  return b;
}
void brightApply(bool force) {
  uint8_t c = (uint8_t)(1 + (uint32_t)effBright() * 254 / 100);
  if (!force && c == lastContrast) return;
  lastContrast = c;
  display.oled_command(0x81);   // SETCONTRAST
  display.oled_command(c);
}
void applySettings() {
  brightApply(true);
  display.invertDisplay(invertOn != 0);
}

// ======================= LED =======================
void ledWrite(bool on) {
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}
void ledFlash(uint32_t ms) {
  ledMode = 2;
  ledUntil = millis() + ms;
}
void ledUpdate() {
  if (ledMode == 2) {
    if (due(ledUntil)) {
      ledMode = 0;
      ledWrite(false);
      return;
    }
    ledWrite((millis() / 150) & 1);
  } else {
    ledWrite(ledMode == 1);
  }
}

// ======================= buttons =======================
void btnUpdate() {
  memset(ev, 0, sizeof ev);
  memset(dn, 0, sizeof dn);
  uint32_t now = millis();
  for (uint8_t i = 0; i < 4; i++) {
    Btn& b = btn[i];
    bool r = !digitalRead(b.pin);   // pressed = LOW
    if (r != b.raw) {
      b.raw = r;
      b.chg = now;
    }
    if (now - b.chg >= 25 && r != b.stable) {
      b.stable = r;
      if (r) {
        b.down = now;
        b.longSent = false;
        dn[i] = true;
      } else if (!b.longSent) {
        ev[i] = 1;                  // short press
      }
    }
    if (b.stable && !b.longSent && now - b.down >= 700) {
      b.longSent = true;
      ev[i] = 2;                    // long press
    }
  }
  for (uint8_t i = 0; i < 4; i++) {  // presses sent from the web page
    if (injHold[i] && due(injHold[i])) injHold[i] = 0;
    if (!inj[i]) continue;
    if (inj[i] == 2) {
      ev[i] = 2;
    } else {
      ev[i] = 1;
      dn[i] = true;
      injHold[i] = now + 150;
    }
    inj[i] = 0;
  }
}
bool held(uint8_t i) {
  return btn[i].stable || (injHold[i] && !due(injHold[i]));
}

// ======================= battery sampling =======================
// Average of 16 raw ADC reads, converted to pack millivolts.
uint16_t batteryReadMv() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 16; i++) {
    sum += analogRead(BATTERY_ADC_PIN);
    delay(1);
  }
  float pin = ((float)sum / 16.0f) / BATTERY_ADC_FULL_SCALE * BATTERY_ADC_REFERENCE_V;
  int mv = (int)(pin * BATTERY_DIVIDER_RATIO * 1000.0f) + BATTERY_CAL_MV;
  return mv < 0 ? 0 : (uint16_t)mv;
}
// Li-ion curve, piecewise linear: 3.00 V = 0 %, 4.20 V = 100 %.
uint8_t batteryPct(uint16_t mv) {
  static const uint16_t MV[5] = { 3000, 3300, 3600, 3900, 4200 };
  static const uint8_t PC[5] = { 0, 10, 40, 75, 100 };
  if (mv <= MV[0]) return 0;
  if (mv >= MV[4]) return 100;
  for (uint8_t i = 0; i < 4; i++) {
    if (mv < MV[i + 1]) {
      return PC[i] + (uint32_t)(mv - MV[i]) * (PC[i + 1] - PC[i]) / (MV[i + 1] - MV[i]);
    }
  }
  return 100;
}

// Forward declarations for functions defined in later modules.
void goSleep();
void wakeUp();
void gameDone(bool win);
void adaptTrait(uint8_t trait, int amount);
void deepSleepNow(uint32_t secs);
void enterMenu();
