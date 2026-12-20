// MorseKey - minimal BLE HID keyboard on NimBLE
#pragma once
#include <stdint.h>

namespace ble {

void begin(const char* deviceName);
bool connected();
bool capsLock();                         // host Caps Lock state (LED report)
void tap(uint8_t usage, uint8_t mods);   // press + release one key (blocks ~20 ms)
void clearBonds();                       // forget all paired hosts

}  // namespace ble
