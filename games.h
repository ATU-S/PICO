#pragma once
// PICO 3.3 games: reaction, memory, snake, pong, tic-tac-toe, dodge.
// Each game exposes start/update/input functions; input routing lives in input.h.

// ======================= reaction =======================
void reactStart() {
  rState = 0;
  rT = millis() + random(1500, 5000);
  ledMode = 0;
}
void reactPress() {
  if (rState == 0) {                    // too early
    rState = 3;
    gLock = millis() + 500;
    ledMode = 0;
  } else if (rState == 1) {             // hit
    rMs = millis() - rGo;
    rState = 2;
    gLock = millis() + 500;
    ledMode = 0;
    if (!reactBest || rMs < reactBest) reactBest = rMs;
    gameDone(rMs < 350);
  }
}

// ======================= memory (Simon-style) =======================
void memStart() {
  mLen = 1;
  seq[0] = random(4);
  mPhase = 0;
  mShowI = 0;
  mOn = false;
  mIn = 0;
  mLit = -1;
  mT = millis() + 700;
}
void memKey(uint8_t i) {
  if (mPhase == 0) return;              // still showing the sequence
  if (mPhase == 2) {                    // game over: any key restarts, B4 exits
    if (i == 3) screen = S_MENU;
    else memStart();
    return;
  }
  mLit = i;
  mLitUntil = millis() + 200;
  if (i != seq[mIn]) {
    mPhase = 2;
    if (mLen - 1 > memBest) memBest = mLen - 1;
    gameDone(mLen > 3);
    return;
  }
  mIn++;
  if (mIn >= mLen) {
    if (mLen >= 20) {
      mPhase = 2;
      memBest = 20;
      gameDone(true);
      return;
    }
    mLen++;
    seq[mLen - 1] = random(4);
    mPhase = 0;
    mShowI = 0;
    mOn = false;
    mIn = 0;
    mT = millis() + 800;
  }
}

// ======================= snake (16 x 7 grid, 8 px cells) =======================
void snakePlaceFood() {
  for (uint8_t tries = 0; tries < 60; tries++) {
    uint8_t x = random(16), y = random(7);
    bool ok = true;
    for (uint8_t i = 0; i < sLen; i++) {
      if (sx[i] == x && sy[i] == y) {
        ok = false;
        break;
      }
    }
    if (ok) {
      sfx = x;
      sfy = y;
      return;
    }
  }
}
void snakeStart() {
  sLen = 3;
  sDir = 1;
  sNextDir = 1;
  sOver = false;
  for (uint8_t i = 0; i < 3; i++) {
    sx[i] = 7 - i;
    sy[i] = 3;
  }
  snakePlaceFood();
  sNext = millis() + 300;
}
void snakeTurn(uint8_t i) {
  sNextDir = (i == 0) ? (sDir + 3) % 4 : (sDir + 1) % 4;
}
void snakeUpdate() {
  if (sOver || !due(sNext)) return;
  sDir = sNextDir;
  static const uint16_t SB[3] = { 340, 260, 190 };
  int iv = (int)SB[gameLvl] - (int)(sLen < 30 ? sLen : 30) * 5;
  sNext = millis() + (iv < 60 ? 60 : iv);
  static const int8_t DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
  int nx = (sx[0] + DX[sDir] + 16) % 16, ny = (sy[0] + DY[sDir] + 7) % 7;
  bool eat = (nx == sfx && ny == sfy);
  int last = eat ? sLen : sLen - 1;
  for (int i = 0; i < last; i++) {
    if (sx[i] == nx && sy[i] == ny) {
      sOver = true;
      gLock = millis() + 600;
      if (sLen - 3 > snakeBest) snakeBest = sLen - 3;
      gameDone(sLen - 3 >= 5);
      return;
    }
  }
  if (eat && sLen < 100) sLen++;
  for (int i = sLen - 1; i > 0; i--) {
    sx[i] = sx[i - 1];
    sy[i] = sy[i - 1];
  }
  sx[0] = nx;
  sy[0] = ny;
  if (eat) snakePlaceFood();
}

// ======================= pong (you vs PICO, first to 5) =======================
void pongServe(int dir) {
  bx = 62;
  by = 30;
  pvx = dir * 2;
  pvy = random(2) ? 1 : -1;
  pPause = millis() + 900;
}
void pongStart() {
  pY = 24;
  aY = 24;
  pS = 0;
  aS = 0;
  pOver = false;
  pongServe(1);
}
void pongUpdate() {
  if (pOver || !due(pNext)) return;
  pNext = millis() + 30;
  if (!due(pPause)) return;
  if (held(0)) pY -= 3;
  if (held(1)) pY += 3;
  pY = constrain(pY, 0, 48);
  int target = by - 6;
  uint8_t chase = gameLvl == 0 ? 5 : (gameLvl == 1 ? 8 : 10);
  if (pvx > 0 && random(10) < chase) {
    if (aY < target) aY++;
    else if (aY > target) aY--;
  } else if (pvx < 0) {
    if (aY < 24) aY++;
    else if (aY > 24) aY--;
  }
  aY = constrain(aY, 0, 48);
  bx += pvx;
  by += pvy;
  if (by <= 0) {
    by = 0;
    pvy = -pvy;
  }
  if (by >= 61) {
    by = 61;
    pvy = -pvy;
  }
  if (pvx < 0 && bx <= 7 && bx >= 1 && by + 3 >= pY && by <= pY + 16) {
    bx = 8;
    pvx = min(4, -pvx + 1);
    pvy = (by + 1 - (pY + 8)) / 4;
    if (pvy == 0) pvy = random(2) ? 1 : -1;
  } else if (pvx > 0 && bx >= 118 && bx <= 124 && by + 3 >= aY && by <= aY + 16) {
    bx = 117;
    pvx = -min(4, pvx + 1);
    pvy = (by + 1 - (aY + 8)) / 4;
    if (pvy == 0) pvy = random(2) ? 1 : -1;
  }
  bool aiScored = bx < 0, pScored = bx > 127;
  if (aiScored || pScored) {
    if (aiScored) aS++;
    else pS++;
    if (pS >= 5 || aS >= 5) {
      pOver = true;
      gLock = millis() + 600;
      if (pS >= 5) pongWins++;
      gameDone(pS >= 5);
    } else {
      pongServe(aiScored ? -1 : 1);
    }
  }
}

// ======================= tic-tac-toe =======================
const uint8_t TTT_LINES[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 },
                                  { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
void tttStart() {
  memset(ttt, 0, sizeof ttt);
  tttCursor = 4;
  tttTurn = 1;
  tttResult = 0;
}
// 0 playing, 1 player wins, 2 PICO wins, 3 draw
uint8_t tttCheck() {
  for (uint8_t i = 0; i < 8; i++) {
    uint8_t a = TTT_LINES[i][0], b = TTT_LINES[i][1], c = TTT_LINES[i][2];
    if (ttt[a] && ttt[a] == ttt[b] && ttt[b] == ttt[c]) return ttt[a];
  }
  for (uint8_t i = 0; i < 9; i++)
    if (!ttt[i]) return 0;
  return 3;
}
// Finds a cell that completes a line for `who`, or -1.
int tttFind(uint8_t who) {
  for (uint8_t i = 0; i < 8; i++) {
    uint8_t a = TTT_LINES[i][0], b = TTT_LINES[i][1], c = TTT_LINES[i][2];
    if (ttt[a] == who && ttt[b] == who && !ttt[c]) return c;
    if (ttt[a] == who && ttt[c] == who && !ttt[b]) return b;
    if (ttt[b] == who && ttt[c] == who && !ttt[a]) return a;
  }
  return -1;
}
void tttMove() {
  if (tttResult) {
    tttStart();
    return;
  }
  if (ttt[tttCursor]) return;
  ttt[tttCursor] = 1;
  tttResult = tttCheck();
  if (!tttResult) {
    int m = tttFind(2);                  // PICO wins if it can
    if (m < 0) m = tttFind(1);           // otherwise block the player
    if (m < 0 && !ttt[4]) m = 4;         // take the centre
    if (m < 0) {                         // otherwise a random free cell
      uint8_t empty[9], n = 0;
      for (uint8_t i = 0; i < 9; i++)
        if (!ttt[i]) empty[n++] = i;
      if (n) m = empty[random(n)];
    }
    if (m >= 0) ttt[m] = 2;
    tttResult = tttCheck();
  }
  if (tttResult == 1) {
    tttWins++;
    gameDone(true);
  } else if (tttResult == 2) {
    gameDone(false);
  } else if (tttResult == 3) {
    gamesPlayed++;
    scheduleSave(5000UL);
    strlcpy(gameMsg, "A draw. Rematch?", sizeof gameMsg);
  }
}

// ======================= dodge (avoid falling blocks) =======================
void dodgeStart() {
  dodgeX = 7;
  dodgeScore = 0;
  dodgeOver = false;
  for (uint8_t i = 0; i < 4; i++) {
    dodgeObsX[i] = random(1, 15);
    dodgeObsY[i] = random(0, 7);
  }
  dodgeNext = millis() + 450;
  dodgeStepStart = millis();
}
uint16_t dodgeStepMs() {
  return gameLvl == 0 ? 480 : (gameLvl == 1 ? 360 : 260);
}
void dodgeUpdate() {
  if (dodgeOver || !due(dodgeNext)) return;
  dodgeStepStart = millis();
  dodgeNext = millis() + dodgeStepMs();
  for (uint8_t i = 0; i < 4; i++) {
    if (dodgeObsY[i] >= 7) {
      dodgeObsY[i] = 0;
      dodgeObsX[i] = random(1, 15);
    } else {
      dodgeObsY[i]++;
    }
    if (dodgeObsY[i] == 7 && dodgeObsX[i] == dodgeX) {
      dodgeOver = true;
      if (dodgeScore > dodgeBest) dodgeBest = dodgeScore;
      gameDone(dodgeScore >= 15);
      return;
    }
  }
  dodgeScore++;
}

// ======================= per-frame game update =======================
void gamesUpdate() {
  if (screen == S_DODGE) dodgeUpdate();
  if (screen == S_SNAKE) snakeUpdate();
  if (screen == S_PONG) pongUpdate();
  if (screen == S_REACT && rState == 0 && due(rT)) {
    rState = 1;
    rGo = millis();
    ledMode = 1;
  }
  if (screen == S_MEM) {
    if (mPhase == 0 && due(mT)) {
      if (!mOn) {
        if (mShowI >= mLen) {
          mPhase = 1;
          mIn = 0;
          mLit = -1;
          ledMode = 0;
        } else {
          mLit = seq[mShowI];
          ledMode = 1;
          mOn = true;
          mT = millis() + 450;
        }
      } else {
        mLit = -1;
        ledMode = 0;
        mOn = false;
        mShowI++;
        mT = millis() + 200;
      }
    }
    if (mPhase == 1 && mLit >= 0 && due(mLitUntil)) mLit = -1;
  }
}
