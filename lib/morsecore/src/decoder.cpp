#include "decoder.h"

namespace mk {

namespace {
const float kCharGapUnits = 2.0f;  // silence longer than this ends a letter
const uint32_t kMinMarkMs = 8;     // shorter marks are contact noise
}  // namespace

Decoder::Decoder()
    : emit_(nullptr),
      ctx_(nullptr),
      table_(nullptr),
      adaptive_(true),
      unit_(60.0f),
      wordGap_(5.0f),
      down_(false),
      tDown_(0),
      tUp_(0),
      len_(0),
      spacePending_(false) {
  pat_[0] = 0;
}

void Decoder::setFixedUnit(uint16_t ms) {
  if (ms == 0) {
    adaptive_ = true;
  } else {
    adaptive_ = false;
    unit_ = (float)ms;
  }
}

void Decoder::reset() {
  down_ = false;
  len_ = 0;
  pat_[0] = 0;
  spacePending_ = false;
}

void Decoder::put(uint32_t cp) {
  if (emit_) emit_(cp, ctx_);
}

void Decoder::flush() {
  if (len_ == 0) return;
  pat_[len_] = 0;
  uint32_t cp = table_ ? table_->decode(pat_) : CP_UNKNOWN;
  len_ = 0;
  pat_[0] = 0;
  put(cp);
  spacePending_ = (cp != CP_BACKSPACE && cp != CP_ENTER);
}

void Decoder::onKey(bool down, uint32_t now) {
  if (down) {
    if (down_) return;
    if (!down_) {
      // Silence before this mark may already have ended a letter / word.
      uint32_t gap = now - tUp_;
      if (len_ > 0 && gap >= (uint32_t)(kCharGapUnits * unit_)) flush();
      if (spacePending_ && gap >= (uint32_t)(wordGap_ * unit_)) put(' ');
    }
    spacePending_ = false;
    down_ = true;
    tDown_ = now;
    return;
  }

  if (!down_) return;
  down_ = false;
  tUp_ = now;
  uint32_t dur = now - tDown_;
  if (dur < kMinMarkMs) return;  // glitch

  bool dah = (float)dur > 2.0f * unit_;
  if (len_ >= MAX_PATTERN) {  // runaway pattern
    len_ = 0;
    put(CP_UNKNOWN);
    return;
  }
  pat_[len_++] = dah ? '-' : '.';

  if (adaptive_) {
    float u = dah ? (float)dur / 3.0f : (float)dur;
    unit_ = 0.7f * unit_ + 0.3f * u;
    if (unit_ < 20.0f) unit_ = 20.0f;
    if (unit_ > 240.0f) unit_ = 240.0f;
  }
}

void Decoder::poll(uint32_t now) {
  if (down_) return;
  uint32_t gap = now - tUp_;
  if (len_ > 0 && gap >= (uint32_t)(kCharGapUnits * unit_)) flush();
  if (len_ == 0 && spacePending_ && gap >= (uint32_t)(wordGap_ * unit_)) {
    put(' ');
    spacePending_ = false;
  }
}

}  // namespace mk
