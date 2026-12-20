// MorseKey - automatic morse message player (pure C++)
#pragma once
#include <stdint.h>

#include <vector>

#include "morse_table.h"

namespace mk {

// Turns text into a key-down / key-up schedule. Prosigns are written <AR>,
// <SK>, <BT>, <KN>, <AS>, <SOS>, <BK>, <VE>, <CL> and sent as one character.
class Player {
 public:
  Player();

  // wpm: character speed. gapScalePct: 100 = standard spacing, 200 = letter
  // and word gaps twice as long (Farnsworth style).
  void configure(uint8_t wpm, uint16_t gapScalePct, const MorseTable* table);

  // Starts sending. Returns false when the text holds nothing sendable.
  bool start(const char* utf8, uint32_t now);
  void stop();
  void tick(uint32_t now);

  bool busy() const { return busy_; }
  bool keyDown() const { return down_; }
  // Index (in characters of the source text) of the character being sent.
  int currentChar() const { return cur_; }
  // Total duration of the loaded message in ms (0 when idle).
  uint32_t durationMs() const { return total_; }

 private:
  struct Ev {
    uint16_t ms;
    uint8_t down;
    uint16_t ch;
  };
  void pushPattern(const char* pat, int ch);

  uint16_t unit_;
  uint16_t scalePct_;
  const MorseTable* table_;
  std::vector<Ev> ev_;
  size_t idx_;
  uint32_t nextAt_;
  uint32_t total_;
  bool busy_;
  bool down_;
  int cur_;
};

}  // namespace mk
