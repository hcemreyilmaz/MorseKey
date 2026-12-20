// MorseKey - maps characters to USB HID key codes for a given PC keyboard layout.
//
// A BLE/USB keyboard sends *key positions* (HID usage codes), not characters.
// The PC then translates them with whatever layout it has active, and there is
// no way for the keyboard to ask which one that is. So the device has to be told
// (setting "keyboard layout") and must press the key that produces the wanted
// character on that layout.
#pragma once
#include <stdint.h>

namespace mk {

enum class Layout : uint8_t { US = 0, TR_Q = 1, TR_F = 2 };

constexpr uint8_t MOD_SHIFT = 0x02;  // left shift
constexpr uint8_t MOD_ALTGR = 0x40;  // right alt (= AltGr)

constexpr uint8_t HID_ENTER = 0x28;
constexpr uint8_t HID_BACKSPACE = 0x2A;
constexpr uint8_t HID_SPACE = 0x2C;

struct KeyStroke {
  uint8_t usage;  // 0 = this character cannot be typed on the layout
  uint8_t mods;
};

// cp: the character wanted on screen (Unicode). capsLockOn: host Caps Lock state
// (taken from the keyboard LED report) so letters still come out right.
KeyStroke mapChar(Layout layout, uint32_t cp, bool capsLockOn);

const char* layoutName(Layout layout);

}  // namespace mk
