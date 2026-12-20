#include "kbd_layout.h"

#include <stddef.h>

namespace mk {

namespace {

constexpr uint8_t S = MOD_SHIFT;
constexpr uint8_t A = MOD_ALTGR;

struct P {
  uint32_t cp;
  uint8_t usage;
  uint8_t mods;
};

// ---- punctuation ------------------------------------------------------------
// HID usage reminders: 1..9 = 0x1E..0x26, 0 = 0x27, '-' key 0x2D, '=' key 0x2E,
// '[' 0x2F, ']' 0x30, '\' 0x31, ';' 0x33, ''' 0x34, '`' 0x35, ',' 0x36,
// '.' 0x37, '/' 0x38.

// US QWERTY
const P kUS[] = {
    {'.', 0x37, 0}, {',', 0x36, 0}, {'?', 0x38, S}, {'/', 0x38, 0},
    {'-', 0x2D, 0}, {'=', 0x2E, 0}, {'+', 0x2E, S}, {':', 0x33, S},
    {';', 0x33, 0}, {'!', 0x1E, S}, {'@', 0x1F, S}, {'(', 0x26, S},
    {')', 0x27, S}, {'&', 0x24, S}, {'\'', 0x34, 0}, {'"', 0x34, S},
    {'$', 0x21, S}, {'_', 0x2D, S}, {'*', 0x25, S}, {'%', 0x22, S},
};

// Turkish Q (Windows "Turkish Q", X11 "tr"). Checked against the X11 keymap:
// '.' and ':' sit on the US '/' key, ',' and ';' on the US '\' key.
// '"' is left out on purpose (its position differs between sources).
const P kTRQ[] = {
    {'.', 0x38, 0}, {':', 0x38, S}, {',', 0x31, 0}, {';', 0x31, S},
    {'?', 0x2D, S}, {'*', 0x2D, 0}, {'-', 0x2E, 0}, {'_', 0x2E, S},
    {'=', 0x27, S}, {'+', 0x21, S}, {'/', 0x24, S}, {'(', 0x25, S},
    {')', 0x26, S}, {'!', 0x1E, S}, {'&', 0x23, S}, {'\'', 0x1F, S},
    {'%', 0x22, S}, {'@', 0x14, A}, {'$', 0x21, A},
};

// Turkish F. Letters are well known; punctuation is from the standard F layout
// but NOT yet verified on hardware - use the keyboard test in the web UI.
const P kTRF[] = {
    {'.', 0x37, 0}, {':', 0x37, S}, {',', 0x38, 0}, {';', 0x38, S},
    {'/', 0x2D, 0}, {'?', 0x2D, S}, {'-', 0x2E, 0}, {'_', 0x2E, S},
    {'+', 0x35, 0}, {'*', 0x35, S}, {'=', 0x27, S}, {'(', 0x25, S},
    {')', 0x26, S}, {'!', 0x1E, S}, {'&', 0x23, S}, {'\'', 0x24, S},
    {'"', 0x1F, S}, {'$', 0x21, S}, {'%', 0x22, S}, {'@', 0x14, A},
};

template <size_t N>
bool find(const P (&tab)[N], uint32_t cp, KeyStroke& out) {
  for (size_t i = 0; i < N; i++)
    if (tab[i].cp == cp) {
      out = {tab[i].usage, tab[i].mods};
      return true;
    }
  return false;
}

// ---- letters ----------------------------------------------------------------
// Turkish F: HID usage of the key that carries each Latin letter a..z.
const uint8_t kFLetters[26] = {
    0x09,  // a
    0x36,  // b
    0x19,  // c
    0x1C,  // d
    0x07,  // e
    0x14,  // f
    0x1A,  // g
    0x12,  // h
    0x16,  // i  (dotted)
    0x1D,  // j
    0x0D,  // k
    0x0F,  // l
    0x0E,  // m
    0x0C,  // n
    0x17,  // o
    0x13,  // p
    0x2F,  // q
    0x18,  // r
    0x10,  // s
    0x0B,  // t
    0x04,  // u
    0x06,  // v
    0x30,  // w
    0x31,  // x
    0x33,  // y
    0x11,  // z
};

// Position of the Turkish-only letters per layout.
struct TrKeys {
  uint8_t c, g, dotless, o, s, u, dotted_i;
};
const TrKeys kTrQKeys = {0x37, 0x2F, 0x0C, 0x36, 0x33, 0x30, 0x34};
const TrKeys kTrFKeys = {0x05, 0x08, 0x15, 0x1B, 0x34, 0x0A, 0x16};

bool isLetterKey(uint32_t cp) {
  if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z')) return true;
  switch (cp) {
    case 0x00E7: case 0x00C7: case 0x011F: case 0x011E: case 0x0131:
    case 0x0130: case 0x00F6: case 0x00D6: case 0x015F: case 0x015E:
    case 0x00FC: case 0x00DC:
      return true;
  }
  return false;
}

// Maps Turkish letters to plain ASCII for layouts that cannot type them.
uint32_t toAscii(uint32_t cp) {
  switch (cp) {
    case 0x00E7: return 'c';
    case 0x00C7: return 'C';
    case 0x011F: return 'g';
    case 0x011E: return 'G';
    case 0x0131: return 'i';
    case 0x0130: return 'I';
    case 0x00F6: return 'o';
    case 0x00D6: return 'O';
    case 0x015F: return 's';
    case 0x015E: return 'S';
    case 0x00FC: return 'u';
    case 0x00DC: return 'U';
    default: return cp;
  }
}

KeyStroke letter(Layout l, uint32_t cp) {
  if (l == Layout::US) {
    cp = toAscii(cp);
    if (cp >= 'a' && cp <= 'z') return {(uint8_t)(0x04 + (cp - 'a')), 0};
    return {(uint8_t)(0x04 + (cp - 'A')), S};
  }

  const TrKeys& k = (l == Layout::TR_Q) ? kTrQKeys : kTrFKeys;
  switch (cp) {
    case 0x00E7: return {k.c, 0};
    case 0x00C7: return {k.c, S};
    case 0x011F: return {k.g, 0};
    case 0x011E: return {k.g, S};
    case 0x0131: return {k.dotless, 0};
    case 0x0130: return {k.dotted_i, S};
    case 0x00F6: return {k.o, 0};
    case 0x00D6: return {k.o, S};
    case 0x015F: return {k.s, 0};
    case 0x015E: return {k.s, S};
    case 0x00FC: return {k.u, 0};
    case 0x00DC: return {k.u, S};
    default: break;
  }

  // ASCII letters on a Turkish layout.
  const bool upper = (cp >= 'A' && cp <= 'Z');
  const uint32_t low = upper ? cp + 32 : cp;
  if (low == 'i') {
    // Turkish has two i's. ASCII 'i' is the dotted one, ASCII 'I' the dotless
    // capital (which lives on the dotless-i key).
    return upper ? KeyStroke{k.dotless, S} : KeyStroke{k.dotted_i, 0};
  }
  uint8_t usage = (l == Layout::TR_F) ? kFLetters[low - 'a']
                                      : (uint8_t)(0x04 + (low - 'a'));
  return {usage, (uint8_t)(upper ? S : 0)};
}

}  // namespace

KeyStroke mapChar(Layout layout, uint32_t cp, bool capsLockOn) {
  if (cp == ' ') return {HID_SPACE, 0};
  if (cp == '\n' || cp == '\r') return {HID_ENTER, 0};
  if (cp == 0x08) return {HID_BACKSPACE, 0};

  if (isLetterKey(cp)) {
    KeyStroke ks = letter(layout, cp);
    // Caps Lock acts like Shift on letters; cancel it out.
    if (capsLockOn) ks.mods ^= S;
    return ks;
  }

  if (cp >= '1' && cp <= '9') return {(uint8_t)(0x1E + (cp - '1')), 0};
  if (cp == '0') return {0x27, 0};

  KeyStroke ks = {0, 0};
  switch (layout) {
    case Layout::US:   find(kUS, cp, ks); break;
    case Layout::TR_Q: find(kTRQ, cp, ks); break;
    case Layout::TR_F: find(kTRF, cp, ks); break;
  }
  return ks;
}

const char* layoutName(Layout l) {
  switch (l) {
    case Layout::US:   return "us";
    case Layout::TR_Q: return "tr_q";
    case Layout::TR_F: return "tr_f";
  }
  return "us";
}

}  // namespace mk
