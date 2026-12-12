#pragma once
// ---------------- PICO 3.3 hardware and build configuration ----------------
// Pins use NodeMCU V1.0 labels (Dx). Do not hold BTN4 (D3 = GPIO0) while resetting.

// ---- Pins ----
#define PIN_SDA    D2   // GPIO4  -> OLED SDA
#define PIN_SCL    D1   // GPIO5  -> OLED SCL
#define PIN_BTN1   D5   // GPIO14 -> button to GND
#define PIN_BTN2   D6   // GPIO12 -> button to GND
#define PIN_BTN3   D7   // GPIO13 -> button to GND
#define PIN_BTN4   D3   // GPIO0  -> button to GND (boot pin)
#define PIN_LED    D8   // GPIO15 -> 220R -> green LED -> GND (no pull-up)
#define PIN_IR     D0   // GPIO16 -> IR module OUT (only when IR_ENABLED)

// ---- Display ----
#define OLED_ADDR          0x3C

// ---- IR proximity (off: battery priority, and D0 is needed for RST timer wake) ----
#define IR_ENABLED         false
#define IR_ACTIVE_LOW      true
#define IR_COOLDOWN_MS     8000UL

// ---- Wi-Fi setup portal (temporary access point; also the OTA password) ----
#define AP_SSID            "PICO-Setup"
#define AP_PASS            "PicoPet-8266"   // change before showing publicly; min 8 chars
#define PORTAL_TIMEOUT_MS  300000UL         // 5 minutes

// ---- Home Wi-Fi for one-time NTP sync at boot. Leave ST_SSID "" to skip. ----
#define ST_SSID            ""
#define ST_PASS            ""
#define TZ_OFFSET_SEC      19800            // India UTC+05:30

// ---- Power save ----
#define NAP_ENABLED        true
#define NAP_AFTER_MS       8000UL           // screen-off delay after falling asleep
#define NAP_SLICE_MS       20000UL          // max light-sleep slice (shortened to next alarm)
#define DEEP_AFTER_MS      1800000UL        // deep sleep after 30 min napping; 0 = never
// Timer wake from deep sleep needs wire D0 -> RST. If 0, idle deep sleep is disabled
// (deep sleep is then used only for the critical-battery auto-off, woken by the RST button).
#define DEEP_TIMER_WAKE    0

// ---- Battery monitor: 100k (battery+ to A0) / 100k (A0 to GND) ----
#define BATTERY_MONITOR_ENABLED  true
#define BATTERY_ADC_PIN          A0
#define BATTERY_DIVIDER_RATIO    2.0f     // Vbattery / Vpin
#define BATTERY_ADC_FULL_SCALE   1023.0f
#define BATTERY_ADC_REFERENCE_V  3.3f     // NodeMCU A0 pin full scale
#define BATTERY_CAL_MV           0        // calibration offset in mV; set after a bench test
#define BATTERY_WARN_MV          3500     // low-battery banner
#define BATTERY_CRITICAL_MV      3200     // auto-off (deep sleep) after 3 readings in a row
#define BATTERY_CRITICAL_COUNT   3
#define BATTERY_READ_MS          30000UL  // periodic sample interval
#define BATTERY_BANNER_MS        6000UL   // banner visible time
#define BATTERY_REMIND_MS        600000UL // repeat low-battery banner every 10 min

// ---- Limits ----
#define MAX_NOTES          5
