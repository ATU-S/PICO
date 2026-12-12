#pragma once
// PICO 3.3 pet: dialogue, personality stats, emotions, cat mode, chaos mode, idle events, sleep.

// ======================= dialogue =======================
const char* const D_START[] = { "Oh, you're back. I was enjoying the silence.", "Booting sarcasm... done.", "Miss me? Don't answer." };
const char* const D_STARTN[] = { "Hi! Ready to hang out?", "Yay, you're here!", "Hello friend!" };
const char* const D_MASH[] = { "That button has done nothing wrong.", "Ow. Rude. Stop poking.", "I am not a stress ball." };
const char* const D_IDLE[] = { "I could have learned a new language by now.", "Hello? Anyone? Just the walls then.", "Fine, ignore me. I'll just sit here." };
const char* const D_IDLEN[] = { "I miss you, come play!", "Want to play a game?" };
const char* const D_WIN[] = { "Fine. You are mildly impressive.", "Beginner's luck. Probably.", "Okay okay, you win. Show-off." };
const char* const D_WINN[] = { "Great job! You rock!", "Wow, nice one!" };
const char* const D_LOSE[] = { "I will pretend that was intentional.", "Better luck next lifetime.", "Bold strategy. Didn't work." };
const char* const D_LOSEN[] = { "Aw, try again!", "So close! Again?" };
const char* const D_NAP[] = { "Entering power-saving nap mode. Try not to miss me.", "Zzz... wake me if it's important." };
const char* const D_WAKE[] = { "Ugh. I was dreaming of silence.", "Oh, you again.", "Five more minutes... fine." };
const char* const D_WAKEN[] = { "Good morning!", "Yawn... hi!" };
const char* const D_POKE[] = { "Poke me again and see what happens.", "Yes? Do you need something?", "I'm busy being adorable." };
const char* const D_POKEN[] = { "Hehe, that tickles!", "Hi hi hi!" };
const char* const D_MISC[] = { "I moved your stuff. Just kidding. Or not.", "Do not look behind you.", "Plotting something. Not telling.", "I stole a pixel. It's mine now." };
const char* const D_JOKE[] = { "Why did the robot cross the road? Firmware.", "I'd tell a UDP joke, but you might not get it.", "There are 10 types of people: binary-literate and not.", "My battery's at 100%. My patience isn't.", "I'm not lazy. I'm in low-power mode." };
const char* const D_LOVE[] = { "Okay, you're my favorite human.", "Don't tell the others. I like you.", "You're alright. Don't let it go to your head." };
const char* const D_BATLOW[] = { "I'm getting tired. Please charge me.", "Running low on juice. Plug me in?" };

#define SARC(s, n) (random(100) < cfg.sarcasm ? PICK(s) : PICK(n))

// Cat mood table (index = catMood). Names are used by the dashboard.
const char* const CAT_MOODS[] = { "Happy", "Sleepy", "Curious", "Grumpy", "Playful", "Lonely", "Excited",
                                  "Mischievous", "Surprised", "Shy", "Confused", "Hungry", "Lazy", "Jealous",
                                  "Proud", "Dreaming", "Bored", "Affectionate", "Frightened", "Hyperactive" };
// Emotion each cat mood shows.
const uint8_t CAT_EMO[20] = { E_HAPPY, E_SLEEPY, E_CURIOUS, E_ANNOYED, E_EXCITED, E_SAD, E_EXCITED, E_MISCHIEF,
                              E_SURPRISED, E_WINK, E_DIZZY, E_HAPPY, E_SLEEPY, E_ANNOYED, E_HAPPY, E_SLEEPY,
                              E_NEUTRAL, E_LOVE, E_SURPRISED, E_DIZZY };

// ======================= personality =======================
void adaptTrait(uint8_t trait, int amount) {
  if (!adaptiveOn) return;
  int delta = amount * adaptStrength / 5;
  if (!delta && amount) delta = amount > 0 ? 1 : -1;
  if (trait == 0) bump(happy, delta);
  else if (trait == 1) bump(curio, delta);
  else if (trait == 2) bump(frnd, delta);
  else if (trait == 3) bump(misch, delta);
  scheduleSave(5000UL);
}

// ======================= sleep / wake =======================
void goSleep() {
  sleeping = true;
  sleepSince = millis();
  ledMode = 0;
  say(PICK(D_NAP), 4000);
}
void wakeUp() {
  touch();
  sleeping = false;
  oledPower(true);
}
void wakeWithGreeting() {
  wakeUp();
  if (energy < 30) energy = 30;
  setEmo(E_SURPRISED, 1000);
  if (catModeOn) {
    catMood = 8;
    catMoodUntil = millis() + 1800;
  }
  say(SARC(D_WAKE, D_WAKEN), 3000);
}

// ======================= emotions =======================
Emo baseEmo() {
  if (sleeping || energy < 20) return E_SLEEPY;
  if (annoy > 60) return E_ANNOYED;
  if (happy > 75) return E_HAPPY;
  if (happy < 20) return E_SAD;
  if (curio > 80) return E_CURIOUS;
  return E_NEUTRAL;
}
void updateEmotion() {
  if (faceHold) {
    emo = (Emo)holdEmo;
    return;
  }
  if (due(emoUntil)) emo = baseEmo();
  if (catModeOn && catMoodUntil && due(catMoodUntil) && !sleeping && !chaosOn) {
    catMood = 0;
    catMoodUntil = 0;
  }
}

// Slow stat drift every 10 s; idle sleep when nothing happens.
void tickStats() {
  static uint32_t t = 0;
  static uint8_t n = 0;
  if (!due(t)) return;
  t = millis() + 10000UL;
  n++;
  bump(annoy, -3);
  if (sleeping) bump(energy, 4);
  else if (n % 12 == 0) bump(energy, -1);
  if (n % 6 == 0) {
    if (happy > 50) bump(happy, -1);
    else if (happy < 50) bump(happy, 1);
    if (curio > 50) bump(curio, -1);
    else if (curio < 50) bump(curio, 1);
    if (millis() - lastAct > 600000UL) {
      bump(happy, -1);
      bump(misch, 2);
    }
  }
  if (!sleeping && !faceHold && screen == S_HOME &&
      (energy < 10 || millis() - lastAct > (uint32_t)idleSleepS * 1000UL)) {
    goSleep();
  }
}

// ======================= idle events =======================
void eventsUpdate() {
  if (!due(nextEvent)) return;
  if (catModeOn) {
    nextEvent = millis() + 10000UL + (uint32_t)random(20001);
  } else {
    uint32_t iv = (uint32_t)map(cfg.freq, 1, 100, 300, 30) * 1000UL;
    nextEvent = millis() + iv / 2 + random(iv);
  }
  if (screen != S_HOME || sleeping || (msgOn && !due(msgUntil))) return;
  lookTarget = random(2) ? 10 : -10;

  if (catModeOn) {
    catMood = (uint8_t)random(20);
    catMoodUntil = millis() + random(1800, 4200);
    setEmo((Emo)CAT_EMO[catMood], 2200);
    uint8_t trick = random(100);
    if (trick < 5) {
      catMood = 15;
      setEmo(E_SLEEPY, 2600);
      say("...zzz...", 2400);
    } else if (trick < 12) {
      lookTarget = 0;
      setEmo(E_CURIOUS, 3000);
      say("*stares*", 1800);
    } else if (trick < 18) {
      setEmo(E_SURPRISED, 1800);
      say("huh?!", 1600);
    } else if (trick < 24) {
      setEmo(E_WINK, 1800);
      say("caught you!", 1800);
    } else if (catMood == 7 || catMood == 19) {
      ledFlash(500);
      say("mrrp!", 1800);
    } else if (catMood == 11) {
      say("snack?", 1800);
    } else if (catMood == 15) {
      say("...zzz...", 2200);
    } else if (catMood == 17) {
      say("purrr", 1800);
    } else if (catMood == 3) {
      say("hmph!", 1800);
    } else if (catMood == 9) {
      say("...", 1600);
    }
    return;
  }

  if (millis() - lastAct > 120000UL) {
    setEmo(E_SAD, 4000);
    say(SARC(D_IDLE, D_IDLEN), 4000);
  } else if (millis() - lastAct > 60000UL && energy < 60 && random(2)) {
    setEmo(E_SLEEPY, 2500);
    say("*yawn*", 2500);
  } else if ((int)random(100) < (cfg.mischief + misch) / 2) {
    setEmo(E_MISCHIEF, 3500);
    say(PICK(D_MISC), 3500);
    ledFlash(600);
    bump(misch, -3);
  } else {
    setEmo(E_CURIOUS, 2500);
  }
}

// Cat schedule: sleep between bedtime and wake-up (needs a trusted clock).
void catSleepScheduleUpdate() {
  if (!catModeOn || !scheduleSleepOn || !clkOk || screen != S_HOME || chaosOn) return;
  uint32_t t = nowSecs();
  uint16_t minuteOfDay = (t % 86400UL) / 60;
  bool inWindow = bedtimeMin == wakeTimeMin ? false
                : (bedtimeMin < wakeTimeMin ? (minuteOfDay >= bedtimeMin && minuteOfDay < wakeTimeMin)
                                            : (minuteOfDay >= bedtimeMin || minuteOfDay < wakeTimeMin));
  if (inWindow && !scheduleSleeping) {
    scheduleSleeping = true;
    catMood = 15;
    goSleep();
  } else if (!inWindow && scheduleSleeping) {
    scheduleSleeping = false;
    if (sleeping) wakeWithGreeting();
  }
}

// ======================= pokes and games =======================
void pokeRegister() {
  uint32_t now = millis();
  if (due(pressWin)) {
    pressCnt = 0;
    pressWin = now + 3000;
  }
  pressCnt++;
  if (pressCnt >= 6) {
    bump(annoy, 25);
    setEmo(E_ANNOYED, 4000);
    say(PICK(D_MASH), 3000);
    pressCnt = 0;
    pressWin = now + 3000;
  }
}

void doPoke() {
  pokeRegister();
  if (catModeOn) {
    catMood = 4;
    catMoodUntil = millis() + 2200;
  }
  pokes++;
  if (pokes % 10 == 0) bump(frnd, 1);
  adaptTrait(0, 2);
  adaptTrait(2, 1);
  scheduleSave(5000UL);
  if (annoy < 50) {
    bump(happy, 2);
    bump(misch, -1);
    if (frnd >= 40 && random(100) < 15) {
      setEmo(E_LOVE, 3000);
      if (catModeOn) {
        catMood = 17;
        catMoodUntil = millis() + 3000;
      }
      say(PICK(D_LOVE), 3000);
    } else {
      setEmo((int)random(100) < cfg.mischief ? E_MISCHIEF : E_HAPPY, 2000);
      say(SARC(D_POKE, D_POKEN), 2500);
    }
  }
}

void gameDone(bool win) {
  gamesPlayed++;
  adaptTrait(3, win ? 1 : -1);
  adaptTrait(0, win ? 2 : -1);
  if (win) {
    if (catModeOn) {
      catMood = 6;
      catMoodUntil = millis() + 5000;
    }
    bump(happy, 8);
    bump(frnd, 1);
    setEmo(E_EXCITED, 10000);
    strlcpy(gameMsg, SARC(D_WIN, D_WINN), sizeof gameMsg);
  } else {
    if (catModeOn) {
      catMood = 3;
      catMoodUntil = millis() + 4500;
    }
    bump(happy, -2);
    setEmo(random(2) ? E_DIZZY : E_MISCHIEF, 10000);
    strlcpy(gameMsg, SARC(D_LOSE, D_LOSEN), sizeof gameMsg);
  }
  say(gameMsg, 10000);
}

// ======================= chaos mode (hold all four buttons) =======================
void chaosUpdate() {
  bool allHeld = held(0) && held(1) && held(2) && held(3);
  static uint32_t allSince = 0;
  if (allHeld) {
    if (!allSince) allSince = millis();
    if (!chaosOn && millis() - allSince >= 900) {
      chaosOn = true;
      chaosUntil = millis() + 30000UL;
      chaosFrameAt = 0;
      chaosFrame = 0;
      wakeUp();
      screen = S_HOME;
      faceHold = false;
      say("CHAOS MODE!", 1800);
      setEmo(E_DIZZY, 30000);
    }
  } else {
    allSince = 0;
  }
  if (!chaosOn) return;
  if (due(chaosUntil)) {
    chaosOn = false;
    setEmo(E_HAPPY, 1800);
    ledMode = 0;
    return;
  }
  if (due(chaosFrameAt)) {
    chaosFrameAt = millis() + 350;
    chaosFrame = (chaosFrame + 1) % 6;
    static const uint8_t ce[6] = { E_DIZZY, E_SURPRISED, E_MISCHIEF, E_WINK, E_EXCITED, E_ANNOYED };
    setEmo((Emo)ce[chaosFrame], 500);
    lookTarget = random(-1, 2) * 12;
    if (chaosFrame == 0 || chaosFrame == 3) ledFlash(180);
  }
}
