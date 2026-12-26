// MorseKey - iambic / straight keyer state machine (pure C++)
#pragma once
#include <stdint.h>

namespace mk {

enum class KeyMode : uint8_t { IambicA = 0, IambicB = 1, Straight = 2 };

// Leading-edge debounce: a change is accepted immediately, then further
// changes are ignored for lockMs. Gives zero press latency for dry contacts;
// bounces right after an edge are swallowed by the lock.
class Debounce {
 public:
  explicit Debounce(uint8_t lockMs = 5) : lock_(lockMs), state_(false), t_(0) {}
  bool update(bool raw, uint32_t now) {
    if ((uint32_t)(now - t_) < lock_) return state_;
    if (raw != state_) {
      state_ = raw;
      t_ = now;
    }
    return state_;
  }
  bool state() const { return state_; }

 private:
  uint8_t lock_;
  bool state_;
  uint32_t t_;
};

// Iambic keyer. Call tick() every millisecond with the debounced paddle states
// (true = contact closed); keyDown() is the resulting key line.
//
// Timing: an element (mark) is 1 unit (dit) or 3 units (dah), followed by a
// 1 unit space. All times are scheduled from the start of the first element,
// so a late tick() (the task was held up by WiFi / BLE) shortens the next
// mark or space instead of pushing every later element back: the rhythm does
// not drift.
//
// Both paddles are watched during the whole mark and the space after it; what
// is sent next is decided when the space ends:
//   1. the opposite element, if its paddle was down at any moment of the mark
//      or the space (even if released since),
//   2. otherwise the same element again, if its paddle is still down or was
//      pressed anew,
//   3. otherwise the keyer stops.
// Holding one paddle repeats its element; holding both alternates.
//
// The same paddle is the exception to "down at any moment": a dit is usually
// held a little longer than the dit itself, so only a NEW press counts, i.e.
// the paddle was open for at least armMs since the element began. This also
// keeps contact bounces from adding elements.
//
//   IambicA : just the rules above (as QMX Iambic A).
//   IambicB : the same, plus: if both paddles were down together during an
//             element and are released when it ends, one more (opposite)
//             element follows the next one (as QMX Iambic B).
//
// Straight: the key follows either paddle directly (no timing is added).
class Keyer {
 public:
  Keyer();

  void configure(uint8_t wpm, KeyMode mode, bool swapPaddles);
  void reset();
  void tick(uint32_t now, bool dit, bool dah);

  bool keyDown() const { return down_; }
  bool busy() const { return phase_ != Phase::Idle; }
  uint16_t ditMs() const { return ditMs_; }

 private:
  enum class Phase : uint8_t { Idle, Mark, Space };
  enum : uint8_t { DIT = 0, DAH = 1 };

  void begin(uint8_t e, uint32_t at, const bool p[2]);
  void track(const bool p[2], uint32_t now);
  void remember(const bool p[2]);
  bool wants(uint8_t e, const bool p[2]) const { return p[e] || mem_[e]; }

  uint16_t ditMs_;
  uint16_t armMs_;  // a paddle must be open this long before a press counts as new
  KeyMode mode_;
  bool swap_;
  Phase phase_;
  bool down_;
  uint8_t last_;       // element being sent / sent last
  uint32_t markEnd_;   // scheduled end of the current mark
  uint32_t spaceEnd_;  // scheduled end of the space after it
  bool mem_[2];        // remembered presses, consumed when that element starts
  bool armed_[2];      // paddle was open >= armMs since the element began
  bool closed_[2];     // paddle state at the previous tick
  uint32_t openAt_[2]; // when the paddle last opened
  bool squeezed_;      // both paddles were down together since the element began
};

}  // namespace mk
