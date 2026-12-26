// MorseKey - persistent settings (stored in NVS through Preferences)
#pragma once
#include <stdint.h>

#include "config.h"

struct Settings {
  // keyer
  uint8_t wpm;          // 5..50
  uint8_t mode;         // 0 = iambic A, 1 = iambic B, 2 = straight key
  bool swap;            // swap dit / dah paddles
  // sound
  uint16_t tone;        // sidetone Hz, 200..1500
  uint8_t volume;       // 0..100
  bool sidetone;
  bool audioBridge;     // drive a piezo between GPIO7 and GPIO10 in anti-phase
  // radio key output
  bool paddleToRig;     // also key the radio from the paddle (not only messages)
  bool keyActiveHigh;   // output level that means "key down"
  // keyboard
  bool typeToPc;        // send decoded text to the PC over BLE
  uint8_t layout;       // 0 = US, 1 = Turkish Q, 2 = Turkish F
  uint8_t caseMode;     // 0 = UPPER, 1 = lower
  bool turkish;         // decode / send Turkish letters
  char trCode[6][9];    // codes for Ç Ğ İ Ö Ş Ü ('.' and '-', empty = none)
  uint8_t wordGap10;    // word gap threshold in units x10 (50 = 5.0)
  // message sending
  uint8_t sendWpm;      // 5..50
  uint16_t farn;        // letter / word gap scale in percent, 100..400
  bool paddleAbort;     // touching the paddle stops a running message
  // texts
  char callsign[16];
  char macros[MACRO_COUNT][MACRO_LEN + 1];
  // device
  char bleName[24];
  char apSsid[33];
  char apPass[33];
};

void settingsDefaults(Settings& s);
void settingsLoad(Settings& s);
void settingsSave(const Settings& s);
void settingsErase();   // wipe everything (factory reset)
