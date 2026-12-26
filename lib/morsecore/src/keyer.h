// MorseKey - iambic / straight keyer state machine (pure C++)
#pragma once
#include <stdint.h>

namespace mk {

enum class KeyMode : uint8_t { IambicA = 0, IambicB = 1, Straight = 2 };

// Leading-edge debounce: a change is accepted immediately, then further
// changes are ignored for lockMs. Gives zero press latency for dry contacts.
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

// Call tick() regularly (every millisecond is plenty) with the debounced
// paddle states (true = contact closed). keyDown() is the resulting key line.
//
//  Both iambic modes remember a press of the opposite paddle made while an
//  element (or the gap after it) is being sent, and send it next, even if the
//  paddle was only tapped (paddle memory).
//  IambicA : after a squeeze, releasing BOTH paddles drops the remembered
//            element, so keying stops after the current element.
//  IambicB : the remembered element is always sent; releasing a squeeze sends
//            one more (opposite) element, like Curtis mode B.
//  Straight: key follows either paddle directly (no timing is added).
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
  enum class Phase : uint8_t { Idle, Element, Gap };
  enum : uint8_t { DIT = 0, DAH = 1 };

  void startElement(uint8_t e, uint32_t now);
  bool wants(uint8_t e, const bool live[2]) const;
  void trackSqueeze(const bool live[2]);

  uint16_t ditMs_;
  KeyMode mode_;
  bool swap_;
  Phase phase_;
  bool down_;
  uint8_t last_;
  uint32_t start_;
  uint32_t len_;
  bool latchElem_[2];
  bool latchGap_[2];
  bool squeezed_;  // both paddles were down at some point since the element began
};

}  // namespace mk
