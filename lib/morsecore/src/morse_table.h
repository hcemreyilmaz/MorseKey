// MorseKey - morse code table (pure C++, no Arduino dependency)
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mk {

// Special code points produced by the decoder.
constexpr uint32_t CP_UNKNOWN = 0xFFFD;  // pattern not in table
constexpr uint32_t CP_BACKSPACE = 0x08;  // "error" prosign (8 dots)
constexpr uint32_t CP_ENTER = 0x0A;      // AA prosign (.-.-) = new line

// Upper-case Turkish letters (Unicode code points)
constexpr uint32_t CP_C_CEDILLA = 0x00C7;  // Ç
constexpr uint32_t CP_G_BREVE = 0x011E;    // Ğ
constexpr uint32_t CP_I_DOT = 0x0130;      // İ
constexpr uint32_t CP_O_UMLAUT = 0x00D6;   // Ö
constexpr uint32_t CP_S_CEDILLA = 0x015E;  // Ş
constexpr uint32_t CP_U_UMLAUT = 0x00DC;   // Ü

// Index into the editable Turkish code list.
enum TrIdx { TR_C = 0, TR_G, TR_I, TR_O, TR_S, TR_U, TR_COUNT };

constexpr size_t MAX_PATTERN = 8;  // longest pattern we accept (error prosign)

class MorseTable {
 public:
  MorseTable();

  // Turkish letters on/off. When off they are never decoded, and when
  // sending they are transliterated (Ç->C, Ğ->G, İ->I, Ö->O, Ş->S, Ü->U).
  void setTurkish(bool on) { turkish_ = on; }
  bool turkish() const { return turkish_; }

  // Edit the code of a Turkish letter. Pattern is a string of '.' and '-',
  // or empty to leave the letter unassigned. Returns false (and changes
  // nothing) if the pattern is malformed or collides with a built-in code.
  bool setTrCode(int idx, const char* pattern);
  const char* trCode(int idx) const;
  void resetTrCodes();

  // Pattern -> code point (CP_UNKNOWN if not found).
  uint32_t decode(const char* pattern) const;

  // Code point -> pattern, or nullptr when the character cannot be sent.
  // Case-insensitive. Turkish letters are transliterated when needed.
  const char* encode(uint32_t cp) const;

  // Pattern of a prosign name such as "AR" or "SK" (nullptr if unknown).
  static const char* prosign(const char* name, size_t len);

  // Folds a code point to its upper-case form (ASCII + Turkish letters).
  static uint32_t upper(uint32_t cp);
  // Lower-case form (ASCII + Turkish letters). Note: ASCII 'I' -> 'i'.
  static uint32_t lower(uint32_t cp);

 private:
  static bool validPattern(const char* p);
  static const char* baseEncode(uint32_t cp);
  bool turkish_;
  char tr_[TR_COUNT][MAX_PATTERN + 1];
};

// Decodes one UTF-8 sequence from *p and advances it. Returns 0 at the end of
// the string and 0xFFFD for malformed input.
uint32_t utf8Next(const char*& p);
// Appends the UTF-8 form of cp to out (at least 5 bytes). Returns length.
size_t utf8Encode(uint32_t cp, char* out);

}  // namespace mk
