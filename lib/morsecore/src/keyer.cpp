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
      len_(0),
      squeezed_(false) {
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
  squeezed_ = false;
  latchElem_[0] = latchElem_[1] = false;
  latchGap_[0] = latchGap_[1] = false;
}

void Keyer::startElement(uint8_t e, uint32_t now) {
  phase_ = Phase::Element;
  down_ = true;
  last_ = e;
  start_ = now;
  len_ = (e == DIT) ? ditMs_ : 3u * ditMs_;
  squeezed_ = false;
  latchElem_[0] = latchElem_[1] = false;
  latchGap_[0] = latchGap_[1] = false;
}

bool Keyer::wants(uint8_t e, const bool live[2]) const {
  return live[e] || latchElem_[e] || latchGap_[e];
}

// Mode A: a squeeze that is fully released cancels the remembered element.
void Keyer::trackSqueeze(const bool live[2]) {
  if (live[DIT] && live[DAH]) squeezed_ = true;
  if (mode_ == KeyMode::IambicA && squeezed_ && !live[DIT] && !live[DAH]) {
    latchElem_[0] = latchElem_[1] = false;
    latchGap_[0] = latchGap_[1] = false;
  }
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
        startElement(DIT, now);
      else if (live[DAH])
        startElement(DAH, now);
      break;

    case Phase::Element:
      trackSqueeze(live);
      // Remember a press of the opposite paddle made during the element.
      if (last_ == DIT && live[DAH]) latchElem_[DAH] = true;
      if (last_ == DAH && live[DIT]) latchElem_[DIT] = true;
      if ((uint32_t)(now - start_) >= len_) {
        down_ = false;
        phase_ = Phase::Gap;
        start_ = now;
        len_ = ditMs_;  // inter-element gap = 1 unit
      }
      break;

    case Phase::Gap: {
      if (live[DIT]) latchGap_[DIT] = true;
      if (live[DAH]) latchGap_[DAH] = true;
      trackSqueeze(live);
      if ((uint32_t)(now - start_) >= len_) {
        const uint8_t opp = (last_ == DIT) ? DAH : DIT;
        if (wants(opp, live))
          startElement(opp, now);
        else if (wants(last_, live))
          startElement(last_, now);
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
