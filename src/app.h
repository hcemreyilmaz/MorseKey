// MorseKey - application core: keyer task, decoder, message player, text buffer
#pragma once
#include <Arduino.h>

#include "settings.h"

namespace app {

struct Status {
  bool ble;
  bool caps;
  bool playing;
  uint32_t elapsedMs;
  uint32_t totalMs;
  int wpm;          // estimated from what is being keyed
  uint32_t seq;     // total bytes of decoded text so far
};

extern Settings settings;  // current settings (copy under the lock to be safe)

void begin();
void applySettings(const Settings& s);  // validates, applies, does not save

// Sends a message as morse on the key output. {CALL} is replaced by the callsign.
bool sendMessage(const String& text, int wpmOverride /*0 = settings*/);
void stopMessage();

Status status();

// Decoded text since byte offset `since`; sets reset when the caller fell behind.
uint32_t textSince(uint32_t since, String& out, bool& reset);

void typeTest();   // types a test string to the PC with the chosen layout
void unpair();

}  // namespace app
