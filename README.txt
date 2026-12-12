PICO 3.3 - desk pet firmware (NodeMCU V1.0 / ESP-12E, SH1106 128x64 OLED)
=======================================================================

BUILD (Arduino IDE 2.x or 1.8.x)
  1. Keep this folder name: PICO_3_3  (must match PICO_3_3.ino).
  2. Board manager: "ESP8266 by ESP8266 Community", version 3.1.x or later.
  3. Libraries (Library Manager):
       - Adafruit GFX Library
       - Adafruit SH110X
       - QRCode by Richard Moore (ricmoo)
  4. Board: "NodeMCU 1.0 (ESP-12E Module)". Flash size: 4MB (FS:1MB OTA:~1019KB) or the
     default 4MB layout that includes LittleFS.
  5. Open PICO_3_3.ino and press Upload. All other .h files are included automatically.

WIRING (NodeMCU labels)
  OLED SDA  -> D2      OLED SCL -> D1      OLED 3V3/GND
  BTN1      -> D5 (to GND)     BTN2 -> D6     BTN3 -> D7     BTN4 -> D3 (to GND)
  LED       -> D8 through 220 ohm to GND (or LED+ on D8, LED- via resistor to GND)
  BATTERY MONITOR (required for the battery feature):
    Battery +  -> 100k -> A0 -> 100k -> GND
    Use the TP4056 battery output (B+/B-), not the USB 5 V rail.
    Do NOT connect more than 3.3 V to A0. The 100k/100k divider halves the cell
    voltage (4.2 V full -> 2.1 V on A0). Measure the real voltage after wiring.
  IR module: not used (IR_ENABLED false in config.h).

BATTERY BEHAVIOUR
  Reading every 30 s (16-sample average, smoothed). Percent uses a Li-ion curve.
  Below 3.50 V: "low battery" banner, repeated every 10 minutes.
  Below 3.20 V on 3 readings in a row: state is saved, the pet shows "BATTERY LOW",
  then deep-sleeps to protect the cell. Press RST to wake it after charging.

CALIBRATION (do this once)
  Measure the battery voltage with a multimeter. Read the pet's reported mV on the
  web page (Battery card). If they differ, set BATTERY_CAL_MV in config.h to
  (multimeter mV - pet mV) and re-flash.

SETTINGS (config.h)
  AP_SSID / AP_PASS    setup Wi-Fi and OTA password. CHANGE AP_PASS before use.
  ST_SSID / ST_PASS    optional home Wi-Fi for NTP time at boot. Blank = skip.
  TZ_OFFSET_SEC        time zone offset in seconds.
  DEEP_TIMER_WAKE      0 (default). Set to 1 only if D0 is wired to RST.

FILES
  config.h   hardware pins, battery and power settings
  core.h     types, globals, settings table, state save/load, buttons, LED, battery sampling
  pet.h      emotions, personality, cat mode, dialogue, game results
  games.h    reaction, memory, snake, pong, tic-tac-toe, dodge
  tools.h    pomodoro, stopwatch, dice, countdown, emotion show, reminders
  ui.h       all screen drawing
  power.h    battery monitor, light sleep (nap), deep sleep, NTP sync
  input.h    button routing per screen
  webui.h    web dashboard page
  web.h      web API, Wi-Fi setup portal, custom animation, OTA update
  PICO_3_3.ino  setup() and loop()

Upgrading from 3.2: state is loaded from the previous state file (format v2 keys are
read). The first save writes the v3 format. Keep a backup of state if needed.
