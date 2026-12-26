#include "keyer.h"

namespace mk {

Keyer::Keyer()
    : ditMs_(60),
      mode_(KeyMode::IambicB),
      swap_(false),
      phase_(Phase::Idle),
      down_(false),
      last_(DAH),
      start_(0),
      len_(0) {
  armed_[0] = armed_[1] = true;
  latchElem_[0] = latchElem_[1] = false;
  latchGap_[0] = latchGap_[1] = false;
}

void Keyer::configure(uint8_t wpm, KeyMode mode, bool swapPaddles) {
  if (wpm < 5) wpm = 5;
  if (wpm > 60) wpm = 60;
  ditMs_ = (uint16_t)(1200u / wpm);  // PARIS standard
  mode_ = mode;
  swap_ = swapPaddles;
}

void Keyer::reset() {
  phase_ = Phase::Idle;
  down_ = false;
  armed_[0] = armed_[1] = true;
  latchElem_[0] = latchElem_[1] = false;
  latchGap_[0] = latchGap_[1] = false;
}

void Keyer::startElement(uint8_t e, uint32_t now, const bool live[2]) {
  phase_ = Phase::Element;
  down_ = true;
  last_ = e;
  start_ = now;
  len_ = (e == DIT) ? ditMs_ : 3u * ditMs_;
  rearm(live);
  latchElem_[0] = latchElem_[1] = false;
  latchGap_[0] = latchGap_[1] = false;
}

// A paddle already held when an element or gap starts is not a new press.
void Keyer::rearm(const bool live[2]) {
  armed_[DIT] = !live[DIT];
  armed_[DAH] = !live[DAH];
}

// Should paddle e be remembered now? Mode B: whenever it is down.
// Mode A: only a new press, i.e. one that started after the element (or gap)
// began; a paddle still held from before and then released adds nothing.
bool Keyer::pressed(uint8_t e, const bool live[2]) {
  if (!live[e]) {
    armed_[e] = true;
    return false;
  }
  return mode_ == KeyMode::IambicB || armed_[e];
}

bool Keyer::wants(uint8_t e, const bool live[2]) const {
  return live[e] || latchElem_[e] || latchGap_[e];
}

void Keyer::tick(uint32_t now, bool dit, bool dah) {
  const bool live[2] = {swap_ ? dah : dit, swap_ ? dit : dah};

  if (mode_ == KeyMode::Straight) {
    phase_ = Phase::Idle;
    down_ = live[DIT] || live[DAH];
    return;
  }

  switch (phase_) {
    case Phase::Idle:
      down_ = false;
      if (live[DIT])
        startElement(DIT, now, live);
      else if (live[DAH])
        startElement(DAH, now, live);
      break;

    case Phase::Element:
    {
      // Remember a press of the opposite paddle made during the element.
      const uint8_t opp = (last_ == DIT) ? DAH : DIT;
      if (pressed(opp, live)) latchElem_[opp] = true;
      if (!live[last_]) armed_[last_] = true;
      if ((uint32_t)(now - start_) >= len_) {
        down_ = false;
        phase_ = Phase::Gap;
        start_ = now;
        len_ = ditMs_;  // inter-element gap = 1 unit
        rearm(live);
      }
    }
      break;

    case Phase::Gap: {
      if (pressed(DIT, live)) latchGap_[DIT] = true;
      if (pressed(DAH, live)) latchGap_[DAH] = true;
      if ((uint32_t)(now - start_) >= len_) {
        const uint8_t opp = (last_ == DIT) ? DAH : DIT;
        if (wants(opp, live))
          startElement(opp, now, live);
        else if (wants(last_, live))
          startElement(last_, now, live);
        else {
          phase_ = Phase::Idle;
          latchElem_[0] = latchElem_[1] = false;
          latchGap_[0] = latchGap_[1] = false;
        }
      }
      break;
    }
  }
}

}  // namespace mk
