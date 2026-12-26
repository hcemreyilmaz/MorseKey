#include "keyer.h"

namespace mk {

Keyer::Keyer()
    : ditMs_(60),
      armMs_(15),
      mode_(KeyMode::IambicB),
      swap_(false),
      phase_(Phase::Idle),
      down_(false),
      last_(DAH),
      markEnd_(0),
      spaceEnd_(0),
      squeezed_(false) {
  for (int e = 0; e < 2; e++) {
    mem_[e] = false;
    armed_[e] = false;
    closed_[e] = false;
    openAt_[e] = 0;
  }
}

void Keyer::configure(uint8_t wpm, KeyMode mode, bool swapPaddles) {
  if (wpm < 5) wpm = 5;
  if (wpm > 60) wpm = 60;
  ditMs_ = (uint16_t)(1200u / wpm);  // PARIS standard
  // A quarter of a dit, but never below 8 ms: longer than any contact bounce
  // the debounce lets through, shorter than a deliberate lift between presses.
  armMs_ = ditMs_ / 4 > 8 ? ditMs_ / 4 : 8;
  mode_ = mode;
  swap_ = swapPaddles;
}

void Keyer::reset() {
  phase_ = Phase::Idle;
  down_ = false;
  mem_[0] = mem_[1] = false;
  armed_[0] = armed_[1] = false;
  squeezed_ = false;
}

void Keyer::begin(uint8_t e, uint32_t at, const bool p[2]) {
  phase_ = Phase::Mark;
  down_ = true;
  last_ = e;
  markEnd_ = at + (e == DIT ? ditMs_ : 3u * ditMs_);
  spaceEnd_ = markEnd_ + ditMs_;
  mem_[e] = false;  // this element is the one that was wanted
  squeezed_ = false;
  // A paddle that is down now is not a new press during this element.
  armed_[DIT] = armed_[DIT] && !p[DIT];
  armed_[DAH] = armed_[DAH] && !p[DAH];
  armed_[e] = false;
}

// Follows how long each paddle has been open, to tell a new press from a
// paddle held over or a bounce.
void Keyer::track(const bool p[2], uint32_t now) {
  for (uint8_t e = 0; e < 2; e++) {
    if (p[e]) {
      closed_[e] = true;
      continue;
    }
    if (closed_[e]) {
      closed_[e] = false;
      openAt_[e] = now;
    }
    if ((uint32_t)(now - openAt_[e]) >= armMs_) armed_[e] = true;
  }
}

void Keyer::remember(const bool p[2]) {
  for (uint8_t e = 0; e < 2; e++) {
    if (!p[e]) continue;
    if (armed_[e]) {
      mem_[e] = true;  // a new press: always sent
      armed_[e] = false;
    } else if (e != last_) {
      mem_[e] = true;  // the opposite paddle counts whenever it is down
    }
  }
  if (p[DIT] && p[DAH]) squeezed_ = true;
}

void Keyer::tick(uint32_t now, bool dit, bool dah) {
  const bool p[2] = {swap_ ? dah : dit, swap_ ? dit : dah};

  if (mode_ == KeyMode::Straight) {
    phase_ = Phase::Idle;
    down_ = p[DIT] || p[DAH];
    return;
  }

  if (phase_ == Phase::Idle) {
    track(p, now);
    if (p[DIT])
      begin(DIT, now, p);  // dit wins a simultaneous press
    else if (p[DAH])
      begin(DAH, now, p);
    return;
  }

  track(p, now);

  if (phase_ == Phase::Mark && (int32_t)(now - markEnd_) >= 0) {
    phase_ = Phase::Space;
    down_ = false;
  }
  remember(p);

  if (phase_ == Phase::Space && (int32_t)(now - spaceEnd_) >= 0) {
    // Keep the rhythm when this tick is a little late; after a long stall
    // start from now rather than squeezing the next element.
    const uint32_t at = (uint32_t)(now - spaceEnd_) <= ditMs_ / 2u ? spaceEnd_ : now;
    const uint8_t opp = (last_ == DIT) ? DAH : DIT;
    // Mode B: a squeeze during this element that has now been released adds
    // one more element after the next one.
    const bool extra = mode_ == KeyMode::IambicB && squeezed_ && !p[DIT] && !p[DAH];
    uint8_t next;
    if (wants(opp, p)) {
      next = opp;
    } else if (wants(last_, p)) {
      next = last_;
    } else {
      phase_ = Phase::Idle;
      mem_[0] = mem_[1] = false;
      return;
    }
    begin(next, at, p);
    if (extra) mem_[next == DIT ? DAH : DIT] = true;
  }
}

}  // namespace mk
