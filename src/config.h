// MorseKey - board configuration (ESP32-C3 Super Mini / C3 Mini)
#pragma once

// ---- Pins -------------------------------------------------------------------
// GPIO2, GPIO8 and GPIO9 are strapping pins and are not used for signals.
#define PIN_DIT 3        // paddle dit contact  -> GND (internal pull-up)
#define PIN_DAH 4        // paddle dah contact  -> GND (internal pull-up)
#define PIN_KEY_OUT 5    // to the radio's key line through a transistor
#define PIN_KEY_OUT2 6   // reserved for a second (dah) output
#define PIN_SIDETONE 7   // PWM audio, needs the RC filter (see docs/wiring.md)
#define PIN_SIDETONE2 10 // piezo's other end: low, or anti-phase in bridge mode
#define PIN_LED 8        // on-board LED, active low on the Super Mini
#define PIN_BUTTON 9     // on-board BOOT button, active low

#define LED_ACTIVE_LOW 1

// ---- Firmware ---------------------------------------------------------------
#define FW_NAME "MorseKey"
#define FW_VERSION "0.1.5"

#define AP_DEFAULT_PASS "morsekey1"
#define BLE_DEFAULT_NAME "MorseKey"

#define TEXT_BUF_SIZE 2048
#define MACRO_COUNT 8
#define MACRO_LEN 96
