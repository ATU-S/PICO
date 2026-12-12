#pragma once
// PICO 3.3 OLED drawing: text helpers, battery icon, face renderer, every screen.

// ======================= tables =======================
// Menu layout: groups, and the item indices launched from the dashboard and the buttons.
// Keep MENU indices stable: the web page launches items by index.
const char* const MENU[] = { "Digital dashboard", "Calendar", "System dashboard", "Custom text board",
                             "Exam countdown", "QR generator", "Reaction game", "Snake", "Pong",
                             "Emotion show", "Pomodoro", "Random", "Countdown", "Status", "Clock",
                             "Stopwatch", "Notes & reminders", "Wi-Fi setup", "Factory reset",
                             "Tic-tac-toe", "Dodge" };
const uint8_t MENU_N = 21;
const char* const MENU_GROUPS[] = { "Daily dashboard", "Productivity", "Games", "PICO personality",
                                    "Time & tools", "Device settings" };
const uint8_t MENU_GROUP_N = 6;
const uint8_t GROUP_ITEMS[][6] = {
  { 0, 1, 2, 3, 4, 5 },          // dashboard, calendar, system, text, exam, QR
  { 16, 10, 12, 255, 255, 255 }, // notes, Pomodoro, countdown
  { 6, 7, 8, 19, 20, 11 },       // reaction, snake, pong, tic-tac-toe, dodge, random
  { 9, 255, 255, 255, 255, 255 },// emotion show
  { 13, 14, 15, 255, 255, 255 }, // status, clock, stopwatch
  { 17, 18, 255, 255, 255, 255 } // Wi-Fi setup, factory reset
};
const uint8_t GROUP_COUNTS[] = { 6, 3, 6, 1, 3, 2 };
const char* const EMO_NAME[] = { "Neutral", "Happy", "Curious", "Sleepy", "Annoyed", "Mischief",
                                 "Excited", "Sad", "Surprised", "Love", "Wink", "Dizzy" };

// Scaling for the face (percent of the current face size).
static int S(int v) {
  return v * gSc / 100;
}
static int X(int v) {
  return 64 + (v - 64) * gSc / 100;
}

// ======================= text helpers =======================
void hdr(const char* t) {
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.print(t);
  display.drawFastHLine(0, 9, 128, WHITE);
}
void center(const char* t, int y, int size) {
  int w = strlen(t) * 6 * size;
  display.setTextSize(size);
  display.setTextColor(WHITE);
  display.setCursor(max(0, (128 - w) / 2), y);
  display.print(t);
}
// Word-wrapped text in a column of `cols` characters, up to maxLines lines.
void wrapPrint(const char* t, int x, int y, int cols, int maxLines) {
  int n = strlen(t), i = 0, line = 0;
  display.setTextSize(1);
  display.setTextColor(WHITE);
  while (i < n && line < maxLines) {
    while (t[i] == ' ') i++;
    int e = i + cols;
    if (e >= n) {
      e = n;
    } else {
      int k = e;
      while (k > i && t[k] != ' ') k--;
      if (k > i) e = k;
    }
    display.setCursor(x, y + line * 9);
    for (int j = i; j < e; j++) display.write(t[j]);
    i = e;
    line++;
  }
}

// Battery icon, 18x8 px at (x, y), with percentage text to its left.
void drawBatteryIcon(int x, int y) {
  if (!batValid) return;
  display.drawRect(x, y, 16, 8, WHITE);
  display.fillRect(x + 16, y + 2, 2, 4, WHITE);
  int fill = (batPct * 12) / 100;
  if (fill > 0) display.fillRect(x + 2, y + 2, fill, 4, WHITE);
  char b[6];
  snprintf(b, sizeof b, "%u%%", batPct);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(x - 6 * strlen(b) - 3, y);
  display.print(b);
}

// ======================= face =======================
// Blink: returns eye openness 8..100 (percent of full height).
int blinkOpen() {
  uint32_t now = millis();
  if (!blinking) {
    if (due(nextBlink)) {
      blinking = true;
      blinkStart = now;
    }
    return 100;
  }
  uint32_t len = (emo == E_SLEEPY) ? 260 : 160;
  uint32_t d = now - blinkStart;
  if (d >= len) {
    blinking = false;
    nextBlink = now + (random(4) == 0 ? 220 : random(2000, 6000));
    return 100;
  }
  uint32_t half = len / 2;
  int v = d < half ? 100 - (int)(d * 100 / half) : (int)((d - half) * 100 / half);
  return v < 8 ? 8 : v;
}

float frand(float a, float b) {
  return a + (b - a) * (random(1000) / 1000.0f);
}
void poseNeutral(FacePose& p) {
  p.ewL = p.ewR = 28;
  p.ehL = p.ehR = 34;
  p.dy = 0;
  p.tlL = p.tlR = 0;
  p.lf = 0;
  p.mw = 16;
  p.mc = 0.2f;
  p.mo = 0;
  p.ch = 0;
  p.cut = 0;
  p.wv = 0;
}
void poseFor(Emo e, FacePose& p) {
  poseNeutral(p);
  switch (e) {
    case E_HAPPY:    p.ehL = p.ehR = 30; p.mw = 26; p.mc = 0.9f; p.ch = 0.8f; p.cut = 1; p.lf = 0.3f; break;
    case E_CURIOUS:  p.ehL = 28; p.ehR = 40; p.ewR = 32; p.lf = 0.6f; p.mw = 10; p.mo = 0.35f; break;
    case E_SLEEPY:   p.ehL = p.ehR = 12; p.lf = -0.3f; p.mw = 10; p.mc = 0; break;
    case E_ANNOYED:  p.ehL = p.ehR = 22; p.tlL = p.tlR = 0.9f; p.mc = -0.7f; p.mw = 18; break;
    case E_MISCHIEF: p.ehL = 34; p.ehR = 18; p.tlL = 0.4f; p.tlR = -0.2f; p.mc = 0.8f; p.mw = 22; break;
    case E_EXCITED:  p.ehL = p.ehR = 38; p.lf = 0.8f; p.mc = 1; p.mo = 0.5f; p.mw = 24; p.ch = 1; break;
    case E_SAD:      p.ehL = p.ehR = 26; p.tlL = p.tlR = -0.7f; p.mc = -0.8f; p.mw = 18; break;
    case E_SURPRISED: p.ewL = p.ewR = 24; p.ehL = p.ehR = 44; p.lf = 1; p.mo = 0.9f; p.mw = 10; break;
    case E_LOVE:     p.mc = 0.8f; p.mw = 22; p.ch = 1; break;
    case E_WINK:     p.ehL = 34; p.ehR = 3; p.lf = 0.2f; p.mc = 0.9f; p.mw = 24; p.ch = 0.6f; break;
    case E_DIZZY:    p.mw = 16; p.wv = 1; break;
    default: break;
  }
}
void stepPose(FacePose& c, const FacePose& t) {
#define STEP(f) c.f += (t.f - c.f) * 0.2f;
  STEP(ewL) STEP(ewR) STEP(ehL) STEP(ehR) STEP(dy) STEP(tlL) STEP(tlR) STEP(lf)
  STEP(mw) STEP(mc) STEP(mo) STEP(ch) STEP(cut) STEP(wv)
#undef STEP
}

void spawnPart(uint8_t kind, float x, float y, float vx, float vy, uint16_t life) {
  for (uint8_t i = 0; i < 6; i++) {
    if (parts[i].life == 0) {
      parts[i].x = x;
      parts[i].y = y;
      parts[i].vx = vx;
      parts[i].vy = vy;
      parts[i].kind = kind;
      parts[i].life = life;
      return;
    }
  }
}
void partsDraw() {
  for (uint8_t i = 0; i < 6; i++) {
    Part& p = parts[i];
    if (p.life == 0) continue;
    p.x += p.vx;
    p.y += p.vy;
    p.life--;
    int x = (int)p.x, y = (int)p.y;
    switch (p.kind) {
      case 0:
        display.drawLine(x - 2, y, x + 2, y, WHITE);
        display.drawLine(x, y - 2, x, y + 2, WHITE);
        break;
      case 1:
        display.fillCircle(x, y, 2, WHITE);
        display.fillTriangle(x - 2, y, x + 2, y, x, y - 4, WHITE);
        break;
      case 2:
        display.fillCircle(x - 1, y, 1, WHITE);
        display.fillCircle(x + 1, y, 1, WHITE);
        display.fillTriangle(x - 2, y, x + 2, y, x, y + 3, WHITE);
        break;
      default:
        display.setTextSize(1);
        display.setTextColor(WHITE);
        display.setCursor(x, y);
        display.print(p.kind == 3 ? '!' : '?');
        break;
    }
  }
}
void emitFx() {
  uint32_t now = millis();
  if (!due(nextFx)) return;
  int ex = X(36 + lookX), ey = gCy - S(14);
  switch (emo) {
    case E_HAPPY:
      spawnPart(0, ex + frand(-10, 10), ey + frand(-6, 4), 0, -0.25f, 30);
      nextFx = now + 450;
      break;
    case E_EXCITED:
      spawnPart(0, frand(8, 120), frand(4, 18), 0, 0, 14);
      nextFx = now + 200;
      break;
    case E_LOVE:
      spawnPart(2, 64, gCy - 18, 0, -0.5f, 40);
      nextFx = now + 500;
      break;
    case E_SAD:
      spawnPart(1, X(90), gCy - 2, 0, 0.7f, 30);
      nextFx = now + 900;
      break;
    case E_ANNOYED:
      spawnPart(1, X(112), 8, 0.2f, 0.3f, 30);
      nextFx = now + 1000;
      break;
    case E_SURPRISED:
      spawnPart(3, X(104), 6, 0, 0, 30);
      nextFx = now + 1500;
      break;
    case E_CURIOUS:
      spawnPart(4, X(104), 6, 0, 0, 30);
      nextFx = now + 1500;
      break;
    default:
      nextFx = now + 500;
      break;
  }
}

void drawBrowLine(int ox, int oy, int ix, int iy) {
  display.drawLine(ox, oy, ix, iy, WHITE);
  display.drawLine(ox, oy + 1, ix, iy + 1, WHITE);
}
// ex = left edge of eye, cy = eye centre y. tilt > 0 = inner end lower (angry), lift > 0 = raised.
void drawEyeFx(bool left, int ex, float w, float h, int cy, int bl, float tilt, float lift, float cut) {
  int ew0 = S((int)w);
  int ew = ew0 * fSize / 100;
  ex += (ew0 - ew) / 2;
  int eh = S((int)h) * fSize / 100 * bl / 100;
  if (eh < 3) eh = 3;
  int top = cy - eh / 2;
  int r = min(min(eh / 2, ew / 2), S(8));
  if (fShape == 1) r = min(r, 2);                   // square
  else if (fShape == 2) r = min(eh / 2, ew / 2);    // pill
  display.fillRoundRect(ex, top, ew, eh, r, WHITE);
  if (cut > 0.5f) {
    display.fillCircle(ex + ew / 2, cy + S(8), S(18), BLACK);
  } else if (fGlint && eh >= 14 && ew >= 12) {
    display.fillCircle(ex + ew / 3, top + eh / 4 + 1, max(1, S(2)), BLACK);
  }
  if (!fBrows) return;
  int by = top - S(6) - (int)(lift * S(4));
  int ix = left ? ex + ew + 2 : ex - 2;
  int ox = left ? ex - 2 : ex + ew + 2;
  int iy = by + (int)(tilt * S(5));
  int oy = by - (int)(tilt * S(1));
  drawBrowLine(ox, oy, ix, iy);
}
void drawLoveEyes(int lx, int rx, int cy) {
  int r = S(7) + ((millis() / 250) % 2);
  int xs[2] = { lx + S(14), rx + S(14) };
  for (uint8_t k = 0; k < 2; k++) {
    int cx = xs[k], y = cy - S(3);
    display.fillCircle(cx - r, y, r, WHITE);
    display.fillCircle(cx + r, y, r, WHITE);
    display.fillTriangle(cx - 2 * r, y + r / 2, cx + 2 * r, y + r / 2, cx, y + 3 * r, WHITE);
  }
}
void drawDizzyEyes(int lx, int rx, int cy) {
  float a = millis() / 150.0f;
  int xs[2] = { lx + S(14), rx + S(14) };
  for (uint8_t k = 0; k < 2; k++) {
    display.drawCircle(xs[k], cy, S(12), WHITE);
    display.fillCircle(xs[k] + (int)(S(7) * cosf(a + k * 3.14f)), cy + (int)(S(7) * sinf(a + k * 3.14f)),
                       max(2, S(3)), WHITE);
  }
}
void drawMouth(const FacePose& p) {
  int cx = X(64), base = gCy + S(20);
  if (p.mo > 0.25f) {
    int r = S(3) + (int)(p.mo * S(4));
    display.fillCircle(cx, base, r, WHITE);
    if (r > 3) display.fillCircle(cx, base, r - 2, BLACK);
    return;
  }
  int w = S((int)p.mw);
  int px = -1, py = 0;
  for (int i = 0; i <= 12; i++) {
    float t = -1.0f + i * (2.0f / 12.0f);
    int yy;
    if (p.wv > 0.5f) yy = base + (int)(sinf(t * 6.28f + millis() / 120.0f) * S(3));
    else yy = base + (int)(p.mc * (1 - t * t) * S(5));
    int x = cx + (int)(t * (w / 2.0f));
    if (px >= 0) {
      display.drawLine(px, py, x, yy, WHITE);
      display.drawLine(px, py + 1, x, yy + 1, WHITE);
    }
    px = x;
    py = yy;
  }
}
void drawCheeks(const FacePose& p) {
  if (p.ch < 0.3f) return;
  int y = gCy + S(12);
  int xs[2] = { X(8), X(108) };
  for (uint8_t k = 0; k < 2; k++)
    for (int dx = 0; dx < 6; dx += 2)
      for (int dy = 0; dy < 3; dy += 2)
        display.drawPixel(xs[k] + dx + (dy / 2) % 2, y + dy, WHITE);
}

void drawFace() {
  uint32_t now = millis();
  if (due(nextLook)) {
    lookTarget = random(-1, 2) * 10;
    nextLook = now + random(1500, 4500);
  }
  if (!fLook) lookTarget = 0;
  int dlt = lookTarget - lookX;
  lookX += dlt > 3 ? 3 : (dlt < -3 ? -3 : dlt);
  int bl = blinkOpen();
  if (sleeping) {
    int t = max(2, S(3));
    display.fillRect(X(22), gCy, S(28), t, WHITE);
    display.fillRect(X(78), gCy, S(28), t, WHITE);
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(104 + ((now / 600) % 3) * 6, 6 + ((now / 600) % 3) * 3);
    display.print("z");
    return;
  }
  poseFor(emo, tgtP);
  stepPose(curP, tgtP);
  float bounce = (emo == E_EXCITED) ? sinf(now / 120.0f) * 3.0f : 0;
  int cy = gCy + S((int)(curP.dy + bounce));
  int lx = X(22 + lookX), rx = X(78 + lookX);
  if (emo == E_LOVE) {
    drawLoveEyes(lx, rx, cy);
  } else if (emo == E_DIZZY) {
    drawDizzyEyes(lx, rx, cy);
  } else {
    drawEyeFx(true, lx, curP.ewL, curP.ehL, cy, bl, curP.tlL, curP.lf, curP.cut);
    drawEyeFx(false, rx, curP.ewR, curP.ehR, cy, bl, curP.tlR, curP.lf, curP.cut);
  }
  if (fMouth) drawMouth(curP);
  if (fCheeks) drawCheeks(curP);
  if (gSc == 100 && fParts) {
    emitFx();
    partsDraw();
  }
}

// ======================= home and widgets =======================
void renderHome() {
  if (msgOn && due(msgUntil)) msgOn = false;
  if (msgOn) {
    gSc = 60;
    gCy = 18;
    drawFace();
    wrapPrint(msgBuf, 0, 38, 21, 3);
    return;
  }
  if (homeWidget == 0) {
    gSc = 100;
    gCy = 28;
    drawFace();
    drawBatteryIcon(106, 0);
    return;
  }
  gSc = 100;
  display.setTextSize(1);
  display.setTextColor(WHITE);
  char b[32];
  if (homeWidget == 1) {
    hdr("PICO CLOCK");
    if (clkValid) {
      int y, m, d, hh, mi, ss, wd;
      civil(nowSecs(), y, m, d, hh, mi, ss, wd);
      snprintf(b, sizeof b, "%02d:%02d", hh, mi);
      center(b, 19, 3);
      snprintf(b, sizeof b, "%s %02d %s%s", DN[wd], d, MN[m], clkOk ? "" : " (stale)");
      center(b, 52, 1);
    } else {
      center("Set time from dashboard", 29, 1);
    }
  } else if (homeWidget == 2) {
    hdr("SYSTEM STATUS");
    snprintf(b, sizeof b, "Heap %u KB", ESP.getFreeHeap() / 1024);
    center(b, 17, 1);
    snprintf(b, sizeof b, "Up %lu min", (unsigned long)(millis() / 60000UL));
    center(b, 30, 1);
    snprintf(b, sizeof b, "Energy %u%%", energy);
    center(b, 43, 1);
    center(batValid ? (batLow ? "Battery LOW" : "Battery OK") : "Battery n/a", 56, 1);
  } else {
    hdr("EXAM COUNTDOWN");
    if (!examDay) {
      center("No exam configured", 27, 1);
    } else {
      snprintf(b, sizeof b, "%ld DAYS", (long)(examDay - todayDays()));
      center(examName, 17, 1);
      center(b, 30, 2);
    }
  }
}

// Low-battery banner over the bottom of the home screen.
void renderBatteryBanner() {
  if (!batLow || !due(batBannerUntil) || screen != S_HOME) return;
  if (millis() >= batBannerUntil) return;
  display.fillRect(0, 54, 128, 10, BLACK);
  char b[24];
  snprintf(b, sizeof b, "LOW BATTERY %u%%", batPct);
  center(b, 55, 1);
}

// ======================= menus and utilities =======================
void renderMenu() {
  if (!menuInGroup) {
    hdr("PICO MENU");
    int top = menuGroupSel < 2 ? 0 : menuGroupSel - 2;
    if (top > MENU_GROUP_N - 5) top = MENU_GROUP_N - 5;
    for (uint8_t row = 0; row < 5; row++) {
      int idx = top + row, y = 14 + row * 10;
      if (idx >= MENU_GROUP_N) break;
      if (idx == menuGroupSel) {
        display.fillRect(0, y - 1, 128, 10, WHITE);
        display.setTextColor(BLACK);
      } else {
        display.setTextColor(WHITE);
      }
      display.setCursor(4, y);
      display.print(MENU_GROUPS[idx]);
      display.setCursor(115, y);
      display.print(">");
    }
  } else {
    hdr(MENU_GROUPS[menuGroupSel]);
    int count = GROUP_COUNTS[menuGroupSel];
    int top = menuItemSel < 2 ? 0 : menuItemSel - 2;
    if (top > count - 5) top = count > 5 ? count - 5 : 0;
    for (uint8_t row = 0; row < 5; row++) {
      int pos = top + row, y = 14 + row * 10;
      if (pos >= count) break;
      uint8_t idx = GROUP_ITEMS[menuGroupSel][pos];
      if (pos == menuItemSel) {
        display.fillRect(0, y - 1, 128, 10, WHITE);
        display.setTextColor(BLACK);
      } else {
        display.setTextColor(WHITE);
      }
      display.setCursor(4, y);
      display.print(MENU[idx]);
    }
  }
  display.setTextColor(WHITE);
}
void renderDigitalDashboard() {
  hdr("PICO DASHBOARD");
  if (clkValid) {
    int y, m, d, hh, mi, ss, wd;
    civil(nowSecs(), y, m, d, hh, mi, ss, wd);
    char b[24];
    snprintf(b, sizeof b, "%02d:%02d:%02d", hh, mi, ss);
    center(b, 15, 2);
    snprintf(b, sizeof b, "%s %02d %s %04d", DN[wd], d, MN[m], y);
    center(b, 37, 1);
  } else {
    center("Set clock in dashboard", 24, 1);
  }
  char b[32], bat[6] = "--";
  if (batValid) snprintf(bat, sizeof bat, "%u%%", batPct);
  snprintf(b, sizeof b, "Heap %uKB  Bat %s", ESP.getFreeHeap() / 1024, bat);
  center(b, 53, 1);
}
void renderCalendar() {
  char title[24];
  snprintf(title, sizeof title, "%s %d", MN[calendarMonth], calendarYear);
  hdr(title);
  const char* days = "SMTWTFS";
  for (uint8_t c = 0; c < 7; c++) {
    display.setCursor(c * 18 + 3, 12);
    display.write(days[c]);
  }
  int first = (daysFromCivil(calendarYear, calendarMonth, 1) + 4) % 7;
  int total = monthDays(calendarYear, calendarMonth);
  int ty = 0, tm = 0, td = 0, hh, mi, ss, wd;
  if (clkValid) civil(nowSecs(), ty, tm, td, hh, mi, ss, wd);
  for (int d = 1; d <= total; d++) {
    int n = first + d - 1, x = (n % 7) * 18 + 4, y = 21 + (n / 7) * 7;
    display.setCursor(x, y);
    bool today = clkValid && ty == calendarYear && tm == calendarMonth && td == d;
    if (today) {
      display.fillCircle(x + 3, y + 3, 6, WHITE);
      display.setTextColor(BLACK);
    }
    display.print(d);
    display.setTextColor(WHITE);
  }
}
void renderSystemDashboard() {
  hdr("SYSTEM DASHBOARD");
  char b[32];
  snprintf(b, sizeof b, "Version %s", PICO_VERSION);
  display.setCursor(0, 13);
  display.print(b);
  snprintf(b, sizeof b, "Uptime %lus", (unsigned long)(millis() / 1000UL));
  display.setCursor(0, 24);
  display.print(b);
  snprintf(b, sizeof b, "Free heap %u bytes", ESP.getFreeHeap());
  display.setCursor(0, 35);
  display.print(b);
  snprintf(b, sizeof b, "Wi-Fi %s", portalOn ? "AP active" : "OFF");
  display.setCursor(0, 46);
  display.print(b);
  if (batValid) snprintf(b, sizeof b, "Battery %u%% (%u mV)", batPct, batMv);
  else snprintf(b, sizeof b, "Battery not measured");
  display.setCursor(0, 57);
  display.print(b);
}
void renderTextBoard() {
  hdr("CUSTOM TEXT BOARD");
  wrapPrint(boardText, 2, 17, 20, 4);
  display.setCursor(0, 57);
  display.print("Edit message on web page");
}
void renderExam() {
  hdr("EXAM COUNTDOWN");
  if (!examDay) {
    center("No exam configured", 23, 1);
    center("Set it on web dashboard", 38, 1);
    return;
  }
  int32_t left = examDay - todayDays();
  center(examName, 14, 1);
  char b[20];
  snprintf(b, sizeof b, "%ld DAYS", (long)left);
  center(b, 29, 2);
  center(left > 0 ? "Keep preparing!" : (left == 0 ? "Exam day!" : "Date has passed"), 54, 1);
}
void renderQr() {
  if (!qrText[0]) {
    center("Enter text or URL", 26, 1);
    return;
  }
  if (!qrReady) {
    qrVersion = strlen(qrText) <= 17 ? 1 : (strlen(qrText) <= 32 ? 2 : 3);
    qrReady = qrcode_initText(&qrCode, qrBuffer, qrVersion, ECC_LOW, qrText) >= 0;
  }
  if (!qrReady) {
    center("QR payload too long", 26, 1);
    return;
  }
  // Dark modules on a white background with a quiet zone.
  const int size = qrCode.size, scale = (qrVersion == 1) ? 2 : 1, quiet = 4;
  const int total = (size + quiet * 2) * scale, ox = (128 - total) / 2, oy = (64 - total) / 2;
  display.fillRect(ox, oy, total, total, WHITE);
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++)
      if (qrcode_getModule(&qrCode, x, y))
        display.fillRect(ox + (x + quiet) * scale, oy + (y + quiet) * scale, scale, scale, BLACK);
}

// ======================= status, clock, stopwatch, notes =======================
void renderStatus() {
  if (statPage == 0) {
    const char* L[] = { "HAP", "ANN", "CUR", "ENE", "FRI", "MIS" };
    uint8_t* V[] = { &happy, &annoy, &curio, &energy, &frnd, &misch };
    display.setTextSize(1);
    display.setTextColor(WHITE);
    for (uint8_t i = 0; i < 6; i++) {
      int y = 2 + i * 10;
      display.setCursor(0, y);
      display.print(L[i]);
      display.drawRect(24, y, 80, 7, WHITE);
      display.fillRect(25, y + 1, (*V[i]) * 78 / 100, 5, WHITE);
      display.setCursor(108, y);
      display.print(*V[i]);
    }
  } else {
    char b[28];
    hdr(cfg.name);
    display.setTextSize(1);
    snprintf(b, sizeof b, "Games:%lu Pokes:%lu", (unsigned long)gamesPlayed, (unsigned long)pokes);
    display.setCursor(0, 14);
    display.print(b);
    snprintf(b, sizeof b, "React best: %u ms", reactBest);
    display.setCursor(0, 24);
    display.print(b);
    snprintf(b, sizeof b, "Memory best: Lv %u", memBest);
    display.setCursor(0, 34);
    display.print(b);
    snprintf(b, sizeof b, "Snake:%u Pong W:%u", snakeBest, pongWins);
    display.setCursor(0, 44);
    display.print(b);
    if (batValid) snprintf(b, sizeof b, "Battery: %u%%", batPct);
    else snprintf(b, sizeof b, "Battery: n/a");
    display.setCursor(0, 54);
    display.print(b);
  }
}
void renderClock() {
  hdr("CLOCK");
  if (!clkValid) {
    center("Time not set", 24, 1);
    center("Use Wi-Fi setup", 38, 1);
    return;
  }
  int y, m, d, hh, mi, ss, wd;
  civil(nowSecs(), y, m, d, hh, mi, ss, wd);
  char b[28];
  int h = hh;
  if (clk12) {
    h = hh % 12;
    if (!h) h = 12;
  }
  snprintf(b, sizeof b, clk12 ? "%2d:%02d:%02d" : "%02d:%02d:%02d", h, mi, ss);
  center(b, 18, 2);
  snprintf(b, sizeof b, "%s%s %d %s %d", clk12 ? (hh >= 12 ? "PM " : "AM ") : "", DN[wd], d, MN[m], y);
  center(b, 42, 1);
  if (!clkOk) center("(stale - reset time)", 54, 1);
}
void renderStopw() {
  hdr("STOPWATCH");
  uint32_t e = swElapsed();
  char b[24];
  snprintf(b, sizeof b, "%02lu:%02lu.%02lu", (unsigned long)(e / 60000UL), (unsigned long)((e / 1000UL) % 60),
           (unsigned long)((e / 10UL) % 100));
  center(b, 18, 2);
  snprintf(b, sizeof b, "Lap %02lu:%02lu.%02lu", (unsigned long)(swLap / 60000UL),
           (unsigned long)((swLap / 1000UL) % 60), (unsigned long)((swLap / 10UL) % 100));
  center(b, 40, 1);
  center(swRun ? "1:Stop 2:Lap 4:Back" : "1:Go 2:Reset 4:Back", 54, 1);
}
void renderNotes() {
  hdr("NOTES  3:on/off 3H:read 4:back");
  for (uint8_t i = 0; i < MAX_NOTES; i++) {
    int y = 13 + i * 10;
    display.setTextSize(1);
    if (i == noteSel) {
      display.fillRect(0, y - 1, 128, 10, WHITE);
      display.setTextColor(BLACK);
    } else {
      display.setTextColor(WHITE);
    }
    display.setCursor(2, y);
    if (notes[i].used) {
      char b[28];
      snprintf(b, sizeof b, "[%c] %02d:%02d %.10s", notes[i].en ? 'x' : ' ', notes[i].hh, notes[i].mm, notes[i].text);
      display.print(b);
    } else {
      display.print("- empty -");
    }
  }
  display.setTextColor(WHITE);
}
void renderAlert() {
  const char* title = "NOTIFICATION";
  if (activeNote >= 0 && notes[activeNote].priority == 2) title = "URGENT REMINDER";
  else if (activeNote >= 0 && notes[activeNote].priority == 1) title = "IMPORTANT NOTE";
  hdr(title);
  wrapPrint(alertTxt, 0, 16, 21, 4);
  center("Press any button: OK", 55, 1);
}
void renderNoteView() {
  hdr("NOTE  B4:BACK");
  wrapPrint(alertTxt, 0, 15, 21, 5);
  center("B3: close", 56, 1);
}

// ======================= games and modes =======================
void renderReact() {
  char b[24];
  if (rState == 0) {
    center("Reaction", 6, 1);
    center("Wait for GO...", 28, 1);
  } else if (rState == 1) {
    center("GO!", 20, 3);
  } else if (rState == 3) {
    center("Too early!", 16, 2);
    center("Press to retry", 44, 1);
  } else {
    snprintf(b, sizeof b, "%lu ms", (unsigned long)rMs);
    center(b, 6, 2);
    snprintf(b, sizeof b, "Best: %u ms", reactBest);
    center(b, 28, 1);
    wrapPrint(gameMsg, 0, 42, 21, 2);
  }
}
void renderMem() {
  for (uint8_t i = 0; i < 4; i++) {
    int x = 4 + i * 31;
    if (mLit == (int8_t)i) display.fillRect(x, 8, 26, 26, WHITE);
    else display.drawRect(x, 8, 26, 26, WHITE);
    display.setTextSize(2);
    display.setTextColor(mLit == (int8_t)i ? BLACK : WHITE);
    display.setCursor(x + 7, 14);
    display.print(i + 1);
  }
  char b[28];
  display.setTextColor(WHITE);
  if (mPhase == 0) {
    snprintf(b, sizeof b, "Watch...  Lv %u", mLen);
    center(b, 42, 1);
  } else if (mPhase == 1) {
    snprintf(b, sizeof b, "Your turn  Lv %u", mLen);
    center(b, 42, 1);
  } else {
    snprintf(b, sizeof b, "Game over! Best Lv %u", memBest);
    center(b, 40, 1);
    center("Any key:again 4:exit", 52, 1);
  }
}
void renderPortal() {
  hdr("WI-FI SETUP");
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 13);
  display.print("SSID: " AP_SSID);
  display.setCursor(0, 23);
  display.print("PASS: " AP_PASS);
  display.setCursor(0, 33);
  display.print("Open 192.168.4.1");
  char b[24];
  uint32_t left = (int32_t)(portalEnd - millis()) > 0 ? (portalEnd - millis()) / 1000UL : 0;
  snprintf(b, sizeof b, "Clients:%d  %lus", WiFi.softAPgetStationNum(), (unsigned long)left);
  display.setCursor(0, 43);
  display.print(b);
  display.setCursor(0, 55);
  display.print("4:Exit");
}
void renderConfirm() {
  hdr("FACTORY RESET");
  center("Erase all data?", 22, 1);
  center("3:YES   4:NO", 40, 1);
}
void renderSnake() {
  for (uint8_t i = 0; i < sLen; i++) display.fillRect(sx[i] * 8 + 1, sy[i] * 8 + 1, 6, 6, WHITE);
  display.fillRect(sx[0] * 8, sy[0] * 8, 8, 8, WHITE);
  display.drawRect(sfx * 8 + 1, sfy * 8 + 1, 6, 6, WHITE);
  display.fillRect(sfx * 8 + 3, sfy * 8 + 3, 2, 2, WHITE);
  char b[28];
  snprintf(b, sizeof b, "Score %u  Best %u", (unsigned)(sLen - 3), snakeBest);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 57);
  display.print(b);
  if (sOver) {
    display.fillRect(14, 14, 100, 30, BLACK);
    display.drawRect(14, 14, 100, 30, WHITE);
    center("GAME OVER", 20, 1);
    center("any key: again", 32, 1);
  }
}
void renderPong() {
  for (int y = 0; y < 64; y += 8) display.drawFastVLine(64, y, 4, WHITE);
  display.fillRect(4, pY, 3, 16, WHITE);
  display.fillRect(121, aY, 3, 16, WHITE);
  display.fillRect(bx, by, 3, 3, WHITE);
  char b[12];
  snprintf(b, sizeof b, "%u:%u", pS, aS);
  center(b, 0, 1);
  if (!due(pPause) && !pOver) center("1:Up 2:Down", 50, 1);
  if (pOver) {
    display.fillRect(14, 16, 100, 32, BLACK);
    display.drawRect(14, 16, 100, 32, WHITE);
    center(pS >= 5 ? "YOU WIN!" : "PICO WINS", 22, 1);
    center("any key: again", 34, 1);
  }
}
void renderTtt() {
  hdr("TIC-TAC-TOE  4:Back");
  for (uint8_t r = 0; r < 3; r++) {
    for (uint8_t c = 0; c < 3; c++) {
      uint8_t i = r * 3 + c;
      int x = 28 + c * 24, y = 13 + r * 14;
      if (i == tttCursor && ((millis() / 300) % 2 == 0)) display.drawRect(x - 2, y - 2, 21, 13, WHITE);
      if (ttt[i] == 1) {
        display.drawLine(x + 3, y + 2, x + 14, y + 10, WHITE);
        display.drawLine(x + 14, y + 2, x + 3, y + 10, WHITE);
      } else if (ttt[i] == 2) {
        display.drawCircle(x + 9, y + 6, 5, WHITE);
      } else {
        display.setTextSize(1);
        display.setCursor(x + 7, y + 2);
        display.print(i + 1);
      }
    }
  }
  if (tttResult == 1) center("YOU WIN!  B3:Again", 56, 1);
  else if (tttResult == 2) center("PICO WINS  B3:Again", 56, 1);
  else if (tttResult == 3) center("DRAW  B3:Again", 56, 1);
  else center("B1/B2:Move B3:Play", 56, 1);
}
void renderDodge() {
  hdr("DODGE  B1/B2:Move");
  uint16_t step = dodgeStepMs();
  float phase = min(1.0f, (millis() - dodgeStepStart) / (float)step);
  for (uint8_t i = 0; i < 4; i++) {
    int x = dodgeObsX[i] * 8, y = 8 + dodgeObsY[i] * 6 - (int)(phase * 6.0f);
    display.fillTriangle(x, y, x - 3, y + 5, x + 3, y + 5, WHITE);
  }
  int bob = (millis() / 180) % 2;
  display.fillRoundRect(dodgeX * 8 - 3, 53 - bob, 7, 8, 2, WHITE);
  char b[24];
  snprintf(b, sizeof b, "Score %u  Best %u", dodgeScore, dodgeBest);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(b);
  if (dodgeOver) {
    display.fillRect(15, 19, 98, 28, BLACK);
    display.drawRect(15, 19, 98, 28, WHITE);
    center("CRASH!", 23, 1);
    center("B3:Retry  B4:Back", 35, 1);
  }
}
void renderShow() {
  gSc = 100;
  gCy = 22;
  drawFace();
  char b[28];
  snprintf(b, sizeof b, "%s  %s%s", EMO_NAME[showIdx], showRandom ? "random" : "in order", showPaused ? " ||" : "");
  center(b, 46, 1);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 56);
  display.print("1:Mode 2:Next 3:Pause");
}
void renderPomo() {
  hdr("POMODORO  4:Back");
  uint32_t r = pomoRemain() / 1000;
  char b[12];
  snprintf(b, sizeof b, "%02lu:%02lu", (unsigned long)(r / 60), (unsigned long)(r % 60));
  center(b, 16, 3);
  center(pomoBreak ? "BREAK" : "WORK", 42, 1);
  center(pomoRun ? "1:Pause 2:Reset" : "1:Go 2:Reset 3:Mode", 54, 1);
}
void renderRand() {
  hdr("RANDOM  4:Back");
  char b[12];
  if (rndMax == 0 && !rndSpin) {
    center("Pick a roll", 28, 1);
  } else if (rndMax == 2) {
    if (rndSpin) center("...", 20, 3);
    else center(rndVal ? "TAILS" : "HEADS", 22, 2);
  } else {
    uint8_t v = rndSpin ? (uint8_t)(random(rndMax) + 1) : rndVal;
    snprintf(b, sizeof b, "%u", v);
    center(b, 16, 3);
    snprintf(b, sizeof b, "d%u", rndMax);
    center(b, 42, 1);
  }
  center("1:Coin 2:d6 3:d20", 54, 1);
}
void renderCd() {
  hdr("COUNTDOWN  4:Back");
  char b[24];
  if (cdTarget == 0) {
    center("No date set", 20, 1);
    center("Set it on the phone page", 34, 1);
    return;
  }
  if (!clkValid) {
    center("Set the clock first", 28, 1);
    return;
  }
  int32_t days = daysUntil(cdTarget);
  if (days > 0) {
    snprintf(b, sizeof b, "%ld", (long)days);
    center(b, 14, 3);
    center("days left", 40, 1);
  } else if (days == 0) {
    center("TODAY!", 18, 2);
  } else {
    center("Done", 18, 2);
  }
  if (cdName[0]) center(cdName, 54, 1);
}
void renderCustomAnimation() {
  if (!customFrameCount) {
    center("No animation", 28, 1);
    return;
  }
  if (due(customFrameAt)) {
    customFrameAt = millis() + customFrameMs;
    customFrameIndex = (customFrameIndex + 1) % customFrameCount;
  }
  hdr("CUSTOM ANIM  B4:EXIT");
  for (uint8_t y = 0; y < 8; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      bool on = (customFrames[customFrameIndex][y * 2 + (x >> 3)] >> (x & 7)) & 1;
      if (on) display.fillRect(x * 8, 11 + y * 6, 7, 5, WHITE);
    }
  }
}
// ======================= dispatcher =======================
void render() {
  if (!oledOn) return;
  if (millis() - lastDraw < 50) return;
  lastDraw = millis();
  display.clearDisplay();
  switch (screen) {
    case S_HOME:        renderHome(); renderBatteryBanner(); break;
    case S_MENU:        renderMenu(); break;
    case S_STATUS:      renderStatus(); break;
    case S_CLOCK:       renderClock(); break;
    case S_STOPW:       renderStopw(); break;
    case S_NOTES:       renderNotes(); break;
    case S_NOTE_VIEW:   renderNoteView(); break;
    case S_ALERT:       renderAlert(); break;
    case S_REACT:       renderReact(); break;
    case S_MEM:         renderMem(); break;
    case S_PORTAL:      renderPortal(); break;
    case S_SHOW:        renderShow(); break;
    case S_POMO:        renderPomo(); break;
    case S_RAND:        renderRand(); break;
    case S_CD:          renderCd(); break;
    case S_SNAKE:       renderSnake(); break;
    case S_PONG:        renderPong(); break;
    case S_TTT:         renderTtt(); break;
    case S_DODGE:       renderDodge(); break;
    case S_CUSTOM:      renderCustomAnimation(); break;
    case S_DASH:        renderDigitalDashboard(); break;
    case S_CALENDAR:    renderCalendar(); break;
    case S_SYS_DASH:    renderSystemDashboard(); break;
    case S_TEXT:        renderTextBoard(); break;
    case S_EXAM:        renderExam(); break;
    case S_QR:          renderQr(); break;
    case S_CONFIRM:     renderConfirm(); break;
  }
  display.display();
}
