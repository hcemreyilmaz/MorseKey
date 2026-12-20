// MorseKey - key-line to text decoder (pure C++)
#pragma once
#include <stdint.h>

#include "morse_table.h"

namespace mk {

// Feed it key transitions (onKey) and call poll() regularly so that letters and
// word spaces are emitted after the silence that ends them.
//
// With a fixed unit (iambic keyer: the unit is exactly the dit length) timing is
// exact. With unit = 0 the unit is learned from the operator (straight key).
class Decoder {
 public:
  typedef void (*EmitFn)(uint32_t cp, void* ctx);

  Decoder();

  void setEmit(EmitFn fn, void* ctx) {
    emit_ = fn;
    ctx_ = ctx;
  }
  void setTable(const MorseTable* t) { table_ = t; }
  void setFixedUnit(uint16_t ms);       // 0 = adaptive
  void setWordGapUnits(float units) { wordGap_ = units; }
  void reset();

  void onKey(bool down, uint32_t now);
  void poll(uint32_t now);

  float unitMs() const { return unit_; }
  int estimatedWpm() const { return (int)(1200.0f / unit_ + 0.5f); }

 private:
  void flush();
  void put(uint32_t cp);

  EmitFn emit_;
  void* ctx_;
  const MorseTable* table_;
  bool adaptive_;
  float unit_;
  float wordGap_;
  bool down_;
  uint32_t tDown_, tUp_;
  char pat_[MAX_PATTERN + 2];
  uint8_t len_;
  bool spacePending_;
};

}  // namespace mk
