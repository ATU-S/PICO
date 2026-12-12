#pragma once
// PICO 3.3 input: button routing per screen, menu navigation, and entering menu items.

void startPortal();   // defined in web.h
void stopPortal();    // defined in web.h

// Opens the menu item currently selected in the menu tree.
void enterMenu() {
  switch (menuSel) {
    case 0: screen = S_DASH; break;
    case 1:
      screen = S_CALENDAR;
      if (clkValid) {
        int y, m, d, hh, mi, ss, wd;
        civil(nowSecs(), y, m, d, hh, mi, ss, wd);
        calendarYear = y;
        calendarMonth = m;
      }
      break;
    case 2: screen = S_SYS_DASH; break;
    case 3: screen = S_TEXT; break;
    case 4: screen = S_EXAM; break;
    case 5: screen = S_QR; break;
    case 6: screen = S_REACT; reactStart(); break;
    case 7: screen = S_SNAKE; snakeStart(); break;
    case 8: screen = S_PONG; pongStart(); break;
    case 9: screen = S_SHOW; showStart(); break;
    case 10: screen = S_POMO; break;
    case 11: screen = S_RAND; rndMax = 0; rndSpin = false; break;
    case 12: screen = S_CD; break;
    case 13: screen = S_STATUS; statPage = 0; break;
    case 14: screen = S_CLOCK; break;
    case 15: screen = S_STOPW; break;
    case 16: screen = S_NOTES; noteSel = 0; break;
    case 17: startPortal(); break;
    case 18: screen = S_CONFIRM; break;
    case 19: screen = S_TTT; tttStart(); break;
    case 20: screen = S_DODGE; dodgeStart(); break;
    default: break;
  }
}

// Launches a menu item by index (used by the web page).
void launchItem(uint8_t n) {
  if (n >= MENU_N) return;
  menuInGroup = false;
  wakeUp();
  faceHold = false;
  ledMode = 0;
  menuSel = n;
  enterMenu();
}

// Button 1..4 pressed (short press) while on `screen`.
void onKey(uint8_t i) {
  switch (screen) {
    case S_HOME:
      if (i == 0) {
        doPoke();
      } else if (i == 1) {
        say(PICK(D_JOKE), 4000);
        setEmo(E_WINK, 3000);
        bump(happy, 1);
      } else if (i == 2) {
        menuInGroup = false;
        screen = S_MENU;
      } else {
        goSleep();
      }
      break;

    case S_MENU:
      if (!menuInGroup) {
        if (i == 0) menuGroupSel = (menuGroupSel + MENU_GROUP_N - 1) % MENU_GROUP_N;
        else if (i == 1) menuGroupSel = (menuGroupSel + 1) % MENU_GROUP_N;
        else if (i == 2) { menuInGroup = true; menuItemSel = 0; }
        else screen = S_HOME;
      } else {
        uint8_t count = GROUP_COUNTS[menuGroupSel];
        if (i == 0) menuItemSel = (menuItemSel + count - 1) % count;
        else if (i == 1) menuItemSel = (menuItemSel + 1) % count;
        else if (i == 2) { menuSel = GROUP_ITEMS[menuGroupSel][menuItemSel]; enterMenu(); }
        else menuInGroup = false;
      }
      break;

    case S_DASH:
      if (i == 0) homeWidget = (homeWidget + 3) % 4;
      else if (i == 1) homeWidget = (homeWidget + 1) % 4;
      else if (i == 3) screen = S_MENU;
      break;

    case S_CALENDAR:
      if (i == 0) {
        if (calendarMonth == 1) { calendarMonth = 12; calendarYear--; } else calendarMonth--;
      } else if (i == 1) {
        if (calendarMonth == 12) { calendarMonth = 1; calendarYear++; } else calendarMonth++;
      } else if (i == 3) {
        screen = S_MENU;
      }
      break;

    case S_SYS_DASH: case S_TEXT: case S_EXAM: case S_QR: case S_CLOCK: case S_CD:
      if (i == 3) screen = S_MENU;
      break;

    case S_STATUS:
      if (i == 3) screen = S_MENU;
      else statPage ^= 1;
      break;

    case S_STOPW:
      if (i == 0) swToggle();
      else if (i == 1) swLapOrReset();
      else if (i == 3) screen = S_MENU;
      break;

    case S_NOTES:
      if (i == 0) noteSel = (noteSel + MAX_NOTES - 1) % MAX_NOTES;
      else if (i == 1) noteSel = (noteSel + 1) % MAX_NOTES;
      else if (i == 2) {
        if (notes[noteSel].used) {
          notes[noteSel].en = !notes[noteSel].en;
          scheduleSave(1000UL);
        }
      } else {
        screen = S_MENU;
      }
      break;

    case S_REACT:
      if (i == 3) screen = S_MENU;
      else if ((rState == 2 || rState == 3) && due(gLock)) reactStart();
      break;

    case S_MEM:
      memKey(i);
      break;

    case S_SHOW:
      if (i == 0) showRandom = !showRandom;
      else if (i == 1) showAdvance();
      else if (i == 2) showPaused = !showPaused;
      else screen = S_MENU;
      break;

    case S_POMO:
      if (i == 0) pomoToggle();
      else if (i == 1) pomoReset();
      else if (i == 2) pomoMode();
      else screen = S_MENU;
      break;

    case S_RAND:
      if (i == 0) rollDice(2);
      else if (i == 1) rollDice(6);
      else if (i == 2) rollDice(20);
      else screen = S_MENU;
      break;

    case S_SNAKE:
      if (i == 3) screen = S_MENU;
      else if (sOver && due(gLock)) snakeStart();
      break;

    case S_PONG:
      if (i == 3) screen = S_MENU;
      else if (pOver && due(gLock)) pongStart();
      break;

    case S_TTT:
      if (i == 3) screen = S_MENU;
      else if (tttResult) tttStart();
      else if (i == 0) tttCursor = (tttCursor + 8) % 9;
      else if (i == 1) tttCursor = (tttCursor + 1) % 9;
      else if (i == 2) tttMove();
      break;

    case S_CUSTOM:
      if (i == 3) {
        customAnimPlaying = false;
        screen = S_HOME;
      }
      break;

    case S_DODGE:
      if (i == 3) screen = S_MENU;
      else if (dodgeOver) { if (i == 2) dodgeStart(); }
      else if (i == 0 && dodgeX > 1) dodgeX--;
      else if (i == 1 && dodgeX < 14) dodgeX++;
      break;

    case S_PORTAL:
      if (i == 3) {
        stopPortal();
        screen = S_MENU;
      }
      break;

    default:
      break;
  }
}

// Confirm screen (factory reset) is a special case of the same routing.
void onConfirmKey(uint8_t i) {
  if (i == 2) factoryReset();
  else if (i == 3) screen = S_MENU;
}

// Per-frame input: wake, alert acknowledge, long-press home, game holds, short presses.
void handleInput() {
  bool any = false;
  for (uint8_t i = 0; i < 4; i++)
    if (ev[i] || dn[i]) any = true;
  if (!any) return;
  bool comboHeld = held(0) && held(1) && held(2);
  if (chaosOn && comboHeld && held(3)) {          // chaos mode owns the combo
    memset(ev, 0, sizeof ev);
    memset(dn, 0, sizeof dn);
    return;
  }
  touch();
  if (sleeping) {
    wakeWithGreeting();
    return;
  }
  if (screen == S_ALERT) {
    for (uint8_t i = 0; i < 4; i++)
      if (ev[i]) {
        reminderAcknowledge();
        break;
      }
    return;
  }
  if (screen == S_NOTES && ev[2] == 2 && notes[noteSel].used) {
    screen = S_NOTE_VIEW;
    strlcpy(alertTxt, notes[noteSel].text, sizeof alertTxt);
    return;
  }
  if (screen == S_NOTE_VIEW) {
    if (ev[3] || ev[2]) screen = S_NOTES;
    return;
  }
  if (ev[3] == 2 && !comboHeld) {                 // long B4 = home
    if (portalOn) stopPortal();
    screen = S_HOME;
    ledMode = 0;
    faceHold = false;
    return;
  }
  if (screen == S_REACT)
    for (uint8_t i = 0; i < 3; i++)
      if (dn[i]) reactPress();
  if (screen == S_SNAKE && !sOver)
    for (uint8_t i = 0; i < 2; i++)
      if (dn[i]) snakeTurn(i);
  if (screen == S_CONFIRM) {
    for (uint8_t i = 0; i < 4; i++)
      if (ev[i]) onConfirmKey(i);
    return;
  }
  for (uint8_t i = 0; i < 4; i++)
    if (ev[i]) onKey(i);
}
