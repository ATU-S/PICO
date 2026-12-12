#pragma once
// PICO 3.3 tools: Pomodoro, stopwatch, dice, countdown, emotion show, reminders (notifications).

// ======================= Pomodoro =======================
uint32_t pomoRemain() {
  if (!pomoRun) return pomoLeft;
  int32_t r = (int32_t)(pomoEnd - millis());
  return r > 0 ? (uint32_t)r : 0;
}
void pomoToggle() {
  if (pomoRun) {
    pomoLeft = pomoRemain();
    pomoRun = false;
  } else {
    if (pomoLeft == 0) pomoLeft = pomoBreak ? POMO_BREAK_MS : POMO_WORK_MS;
    pomoEnd = millis() + pomoLeft;
    pomoRun = true;
  }
}
void pomoReset() {
  pomoRun = false;
  pomoLeft = pomoBreak ? POMO_BREAK_MS : POMO_WORK_MS;
}
void pomoMode() {
  pomoRun = false;
  pomoBreak = !pomoBreak;
  pomoLeft = pomoBreak ? POMO_BREAK_MS : POMO_WORK_MS;
}
void pomoUpdate() {
  if (!pomoRun || !due(pomoEnd)) return;
  pomoRun = false;
  pomoBreak = !pomoBreak;
  pomoLeft = pomoBreak ? POMO_BREAK_MS : POMO_WORK_MS;
  wakeUp();
  ledFlash(3000);
  setEmo(E_EXCITED, 8000);
  say(pomoBreak ? "Work's over. Go touch some grass." : "Break's over. Back to work, slacker.", 8000);
}

// ======================= stopwatch =======================
uint32_t swElapsed() {
  return swAcc + (swRun ? millis() - swStart : 0);
}
void swToggle() {
  if (swRun) {
    swAcc += millis() - swStart;
    swRun = false;
  } else {
    swStart = millis();
    swRun = true;
  }
}
void swLapOrReset() {
  if (swRun) {
    swLap = swElapsed();
  } else {
    swAcc = 0;
    swLap = 0;
  }
}

// ======================= dice and coin =======================
void rollDice(uint8_t sides) {
  rndMax = sides;
  rndVal = (sides == 2) ? (uint8_t)random(2) : (uint8_t)(random(sides) + 1);
  rndSpin = true;
  rndEnd = millis() + 700;
  touch();
}
void rndUpdate() {
  if (rndSpin && due(rndEnd)) rndSpin = false;
}

// ======================= countdown and exam =======================
// Whole days until a stored local-midnight date. Needs a trusted clock.
int32_t daysUntil(uint32_t targetSecs) {
  return (int32_t)(targetSecs / 86400UL) - (int32_t)(nowSecs() / 86400UL);
}
// Today as days since 1970 (0 when the clock is not trusted).
int32_t todayDays() {
  return clkOk ? (int32_t)(nowSecs() / 86400UL) : 0;
}

// ======================= emotion show =======================
void showStart() {
  showIdx = 0;
  showPaused = false;
  showNext = millis() + (uint32_t)showSecs * 1000UL;
}
void showAdvance() {
  if (showRandom) {
    uint8_t n;
    do {
      n = random(12);
    } while (n == showIdx);
    showIdx = n;
  } else {
    showIdx = (showIdx + 1) % 12;
  }
  showNext = millis() + (uint32_t)showSecs * 1000UL;
  lookTarget = random(-1, 2) * 10;
}
void showUpdate() {
  if (screen != S_SHOW) return;
  if (!showPaused && due(showNext)) showAdvance();
  emo = (Emo)showIdx;
  emoUntil = millis() + 2000;
}

// ======================= reminders (notifications) =======================
// Reminders may interrupt menus and the dashboard, never a game or the Wi-Fi portal.
bool notifyOk() {
  switch (screen) {
    case S_REACT: case S_MEM: case S_SNAKE: case S_PONG: case S_TTT: case S_DODGE:
    case S_CUSTOM: case S_PORTAL:
      return false;
    default:
      return true;
  }
}

// Marks reminders that are due this minute and restores unacknowledged ones after a reboot.
void reminderSchedule() {
  static uint32_t lastMinute = 0xFFFFFFFFUL;
  if (clkOk) {
    uint32_t now = nowSecs(), day = now / 86400UL, minuteKey = now / 60UL;
    if (minuteKey != lastMinute) {
      lastMinute = minuteKey;
      int mod = (now % 86400UL) / 60;
      bool changed = false;
      for (uint8_t i = 0; i < MAX_NOTES; i++) {
        Note& nt = notes[i];
        if (!nt.used || !nt.en) continue;
        if (nt.hh * 60 + nt.mm != mod) continue;
        if (nt.lastFireDay == day) continue;
        nt.lastFireDay = day;
        if (!nt.daily) nt.en = false;
        if (pendingNote < 0) pendingNote = i;
        changed = true;
      }
      if (changed) scheduleSave(2000UL);
    }
  }
  // Restore an unacknowledged reminder that survived a reboot.
  if (activeNote < 0 && pendingNote < 0) {
    for (uint8_t i = 0; i < MAX_NOTES; i++) {
      if (notes[i].used && notes[i].lastFireDay > notes[i].ackDay) {
        pendingNote = i;
        break;
      }
    }
  }
}

// Starts the next pending reminder. Called when the device can show it.
void reminderActivate() {
  if (activeNote >= 0 || pendingNote < 0 || !notifyOk()) return;
  int8_t cand = pendingNote;
  pendingNote = -1;
  if (cand < 0 || cand >= MAX_NOTES || !notes[cand].used) return;
  if (notes[cand].lastFireDay <= notes[cand].ackDay) return;
  activeNote = cand;
  activeNoteDay = notes[cand].lastFireDay;
  noteRepeatAt = millis();
}

// Shows the active reminder when its repeat timer is due, and handles its timeout.
void reminderUpdate() {
  if (noteAlertVisible && due(alertEnd)) {
    noteAlertVisible = false;
    screen = noteReturnScreen;
    noteRepeatAt = millis() + (uint32_t)(activeNote >= 0 ? notes[activeNote].repeatMin : 5) * 60000UL;
  }
  if (activeNote >= 0 && (!notes[activeNote].used || notes[activeNote].ackDay == activeNoteDay)) {
    activeNote = -1;                      // acknowledged or deleted elsewhere
    if (noteAlertVisible) {
      noteAlertVisible = false;
      screen = noteReturnScreen;
    }
  }
  if (activeNote >= 0 && !noteAlertVisible && due(noteRepeatAt) && notifyOk()) {
    strlcpy(alertTxt, notes[activeNote].text, sizeof alertTxt);
    noteAlertVisible = true;
    noteReturnScreen = (screen == S_ALERT || screen == S_NOTE_VIEW) ? S_HOME : screen;
    screen = S_ALERT;
    alertEnd = millis() + 10000UL;
    ledUntil = alertEnd;
    ledMode = 2;
    wakeUp();
    if (catModeOn) {
      catMood = notes[activeNote].priority == 2 ? 6 : (notes[activeNote].priority == 1 ? 2 : 0);
      setEmo(notes[activeNote].priority == 2 ? E_EXCITED : E_CURIOUS, 1800);
    }
  }
}

// Any button press while the alert shows acknowledges it.
void reminderAcknowledge() {
  if (activeNote >= 0 && activeNote < MAX_NOTES && notes[activeNote].used) {
    notes[activeNote].ackDay = activeNoteDay;
    scheduleSave(1000UL);
  }
  noteAlertVisible = false;
  activeNote = -1;
  screen = noteReturnScreen;
  ledMode = 0;
}
