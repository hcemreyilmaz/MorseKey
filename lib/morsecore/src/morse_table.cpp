#include "morse_table.h"

#include <string.h>

namespace mk {

namespace {

struct Entry {
  const char* code;
  uint32_t cp;
};

// International Morse (ITU-R M.1677) plus two common conveniences:
//   .-.-     (AA, "new line")  -> Enter
//   ........ (error)           -> Backspace
const Entry kBase[] = {
    {".-", 'A'},       {"-...", 'B'},     {"-.-.", 'C'},     {"-..", 'D'},
    {".", 'E'},        {"..-.", 'F'},     {"--.", 'G'},      {"....", 'H'},
    {"..", 'I'},       {".---", 'J'},     {"-.-", 'K'},      {".-..", 'L'},
    {"--", 'M'},       {"-.", 'N'},       {"---", 'O'},      {".--.", 'P'},
    {"--.-", 'Q'},     {".-.", 'R'},      {"...", 'S'},      {"-", 'T'},
    {"..-", 'U'},      {"...-", 'V'},     {".--", 'W'},      {"-..-", 'X'},
    {"-.--", 'Y'},     {"--..", 'Z'},

    {"-----", '0'},    {".----", '1'},    {"..---", '2'},    {"...--", '3'},
    {"....-", '4'},    {".....", '5'},    {"-....", '6'},    {"--...", '7'},
    {"---..", '8'},    {"----.", '9'},

    {".-.-.-", '.'},   {"--..--", ','},   {"..--..", '?'},   {".----.", '\''},
    {"-.-.--", '!'},   {"-..-.", '/'},    {"-.--.", '('},    {"-.--.-", ')'},
    {".-...", '&'},    {"---...", ':'},   {"-.-.-.", ';'},   {"-...-", '='},
    {".-.-.", '+'},    {"-....-", '-'},   {"..--.-", '_'},   {".-..-.", '"'},
    {"...-..-", '$'},  {".--.-.", '@'},

    {".-.-", CP_ENTER}, {"........", CP_BACKSPACE},
};
const size_t kBaseCount = sizeof(kBase) / sizeof(kBase[0]);

struct Prosign {
  const char* name;
  const char* code;
};
const Prosign kProsigns[] = {
    {"AR", ".-.-."},   {"SK", "...-.-"},  {"BT", "-...-"},
    {"KN", "-.--."},   {"AS", ".-..."},   {"SOS", "...---..."},
    {"BK", "-...-.-"}, {"VE", "...-."},   {"CL", "-.-..-.."},
    {"HH", "........"},
};

const char* const kDefaultTr[TR_COUNT] = {
    "-.-..",  // Ç  (same as French/Portuguese Ç)
    "--.-.",  // Ğ  (same as Esperanto Ĝ)
    "",       // İ  (no common code; İ is sent as plain I)
    "---.",   // Ö  (Gerke / German Ö)
    ".--..",  // Ş  (provisional - no established standard)
    "..--",   // Ü  (Gerke / German Ü)
};

}  // namespace

MorseTable::MorseTable() : turkish_(false) { resetTrCodes(); }

void MorseTable::resetTrCodes() {
  for (int i = 0; i < TR_COUNT; i++) {
    strncpy(tr_[i], kDefaultTr[i], MAX_PATTERN);
    tr_[i][MAX_PATTERN] = 0;
  }
}

bool MorseTable::validPattern(const char* p) {
  size_t n = strlen(p);
  if (n == 0 || n > MAX_PATTERN) return false;
  for (size_t i = 0; i < n; i++)
    if (p[i] != '.' && p[i] != '-') return false;
  return true;
}

bool MorseTable::setTrCode(int idx, const char* pattern) {
  if (idx < 0 || idx >= TR_COUNT || !pattern) return false;
  if (pattern[0] == 0) {
    tr_[idx][0] = 0;
    return true;
  }
  if (!validPattern(pattern)) return false;
  for (size_t i = 0; i < kBaseCount; i++)
    if (strcmp(kBase[i].code, pattern) == 0) return false;
  for (int i = 0; i < TR_COUNT; i++)
    if (i != idx && strcmp(tr_[i], pattern) == 0) return false;
  strncpy(tr_[idx], pattern, MAX_PATTERN);
  tr_[idx][MAX_PATTERN] = 0;
  return true;
}

const char* MorseTable::trCode(int idx) const {
  if (idx < 0 || idx >= TR_COUNT) return "";
  return tr_[idx];
}

uint32_t MorseTable::decode(const char* pattern) const {
  for (size_t i = 0; i < kBaseCount; i++)
    if (strcmp(kBase[i].code, pattern) == 0) return kBase[i].cp;
  if (turkish_) {
    static const uint32_t cps[TR_COUNT] = {CP_C_CEDILLA, CP_G_BREVE, CP_I_DOT,
                                           CP_O_UMLAUT,  CP_S_CEDILLA,
                                           CP_U_UMLAUT};
    for (int i = 0; i < TR_COUNT; i++)
      if (tr_[i][0] && strcmp(tr_[i], pattern) == 0) return cps[i];
  }
  return CP_UNKNOWN;
}

const char* MorseTable::baseEncode(uint32_t cp) {
  if (cp == CP_ENTER || cp == CP_BACKSPACE) return nullptr;
  for (size_t i = 0; i < kBaseCount; i++)
    if (kBase[i].cp == cp) return kBase[i].code;
  return nullptr;
}

const char* MorseTable::encode(uint32_t cp) const {
  uint32_t c = upper(cp);
  int tr = -1;
  uint32_t base = c;
  switch (c) {
    case CP_C_CEDILLA: tr = TR_C; base = 'C'; break;
    case CP_G_BREVE:   tr = TR_G; base = 'G'; break;
    case CP_I_DOT:     tr = TR_I; base = 'I'; break;
    case CP_O_UMLAUT:  tr = TR_O; base = 'O'; break;
    case CP_S_CEDILLA: tr = TR_S; base = 'S'; break;
    case CP_U_UMLAUT:  tr = TR_U; base = 'U'; break;
    default: break;
  }
  if (tr >= 0 && turkish_ && tr_[tr][0]) return tr_[tr];
  return baseEncode(base);
}

const char* MorseTable::prosign(const char* name, size_t len) {
  for (const Prosign& p : kProsigns) {
    if (strlen(p.name) != len) continue;
    bool same = true;
    for (size_t i = 0; i < len && same; i++) {
      char a = name[i];
      if (a >= 'a' && a <= 'z') a = (char)(a - 32);
      if (a != p.name[i]) same = false;
    }
    if (same) return p.code;
  }
  return nullptr;
}

uint32_t MorseTable::upper(uint32_t cp) {
  if (cp >= 'a' && cp <= 'z') return cp - 32;
  switch (cp) {
    case 0x00E7: return CP_C_CEDILLA;
    case 0x011F: return CP_G_BREVE;
    case 0x00F6: return CP_O_UMLAUT;
    case 0x015F: return CP_S_CEDILLA;
    case 0x00FC: return CP_U_UMLAUT;
    case 0x0131: return 'I';  // dotless i
    default: return cp;
  }
}

uint32_t MorseTable::lower(uint32_t cp) {
  if (cp >= 'A' && cp <= 'Z') return cp + 32;
  switch (cp) {
    case CP_C_CEDILLA: return 0x00E7;
    case CP_G_BREVE:   return 0x011F;
    case CP_O_UMLAUT:  return 0x00F6;
    case CP_S_CEDILLA: return 0x015F;
    case CP_U_UMLAUT:  return 0x00FC;
    case CP_I_DOT:     return 'i';
    default: return cp;
  }
}

uint32_t utf8Next(const char*& p) {
  const unsigned char* s = (const unsigned char*)p;
  if (*s == 0) return 0;
  uint32_t c = *s;
  int extra = 0;
  if (c < 0x80) {
    p++;
    return c;
  } else if ((c & 0xE0) == 0xC0) {
    c &= 0x1F; extra = 1;
  } else if ((c & 0xF0) == 0xE0) {
    c &= 0x0F; extra = 2;
  } else if ((c & 0xF8) == 0xF0) {
    c &= 0x07; extra = 3;
  } else {
    p++;
    return 0xFFFD;
  }
  s++;
  for (int i = 0; i < extra; i++) {
    if ((*s & 0xC0) != 0x80) {  // truncated sequence
      p = (const char*)s;
      return 0xFFFD;
    }
    c = (c << 6) | (*s & 0x3F);
    s++;
  }
  p = (const char*)s;
  return c;
}

size_t utf8Encode(uint32_t cp, char* out) {
  if (cp < 0x80) {
    out[0] = (char)cp;
    out[1] = 0;
    return 1;
  } else if (cp < 0x800) {
    out[0] = (char)(0xC0 | (cp >> 6));
    out[1] = (char)(0x80 | (cp & 0x3F));
    out[2] = 0;
    return 2;
  } else if (cp < 0x10000) {
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    out[3] = 0;
    return 3;
  }
  out[0] = (char)(0xF0 | (cp >> 18));
  out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
  out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
  out[3] = (char)(0x80 | (cp & 0x3F));
  out[4] = 0;
  return 4;
}

}  // namespace mk
