// MorseKey - GPIO, key output and sidetone
#pragma once
#include <stdint.h>

#include "settings.h"

namespace hw {

void begin(const Settings& s);
void applySettings(const Settings& s);  // tone, volume, key polarity

bool readDit();  // raw contact state, true = closed
bool readDah();
bool buttonPressed();

void setKey(bool down);       // radio key line
void setSidetone(bool on);    // target state; the envelope is ramped in tickAudio
void tickAudio();             // call once per millisecond
void setLed(bool on);

}  // namespace hw
