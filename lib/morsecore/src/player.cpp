#include "player.h"

#include <string.h>

namespace mk {

Player::Player()
    : unit_(60),
      scalePct_(100),
      table_(nullptr),
      idx_(0),
      nextAt_(0),
      total_(0),
      busy_(false),
      down_(false),
      cur_(-1) {}

void Player::configure(uint8_t wpm, uint16_t gapScalePct,
                       const MorseTable* table) {
  if (wpm < 5) wpm = 5;
  if (wpm > 60) wpm = 60;
  unit_ = (uint16_t)(1200u / wpm);
  if (gapScalePct < 100) gapScalePct = 100;
  if (gapScalePct > 500) gapScalePct = 500;
  scalePct_ = gapScalePct;
  table_ = table;
}

void Player::pushPattern(const char* pat, int ch) {
  const size_t n = strlen(pat);
  for (size_t i = 0; i < n; i++) {
    ev_.push_back({(uint16_t)(pat[i] == '-' ? 3 * unit_ : unit_), 1, (uint16_t)ch});
    if (i + 1 < n) ev_.push_back({unit_, 0, (uint16_t)ch});
  }
  // Gap that ends the character: 3 units (scaled).
  ev_.push_back({(uint16_t)(3u * unit_ * scalePct_ / 100u), 0, (uint16_t)ch});
}

bool Player::start(const char* utf8, uint32_t now) {
  stop();
  if (!utf8 || !table_) return false;
  ev_.clear();

  int ch = 0;
  const char* p = utf8;
  while (*p) {
    const char* before = p;
    uint32_t cp = utf8Next(p);
    if (cp == 0) break;

    if (cp == '<') {  // prosign such as <AR>
      const char* q = p;
      while (*q && *q != '>' && (q - p) < 4) q++;
      if (*q == '>') {
        const char* code = MorseTable::prosign(p, (size_t)(q - p));
        if (code) {
          pushPattern(code, ch);
          p = q + 1;
          ch++;
          continue;
        }
      }
    }

    if (cp == ' ' || cp == '\n' || cp == '\r' || cp == '\t') {
      // Word gap is 7 units total; 3 were already added after the last letter.
      if (!ev_.empty())
        ev_.push_back({(uint16_t)(4u * unit_ * scalePct_ / 100u), 0, (uint16_t)ch});
    } else {
      const char* pat = table_->encode(cp);
      if (pat) pushPattern(pat, ch);
    }
    (void)before;
    ch++;
  }

  // Nothing to key?
  bool any = false;
  total_ = 0;
  for (const Ev& e : ev_) {
    if (e.down) any = true;
    total_ += e.ms;
  }
  if (!any) {
    ev_.clear();
    total_ = 0;
    return false;
  }

  idx_ = 0;
  down_ = ev_[0].down != 0;
  cur_ = ev_[0].ch;
  nextAt_ = now + ev_[0].ms;
  busy_ = true;
  return true;
}

void Player::stop() {
  busy_ = false;
  down_ = false;
  cur_ = -1;
  ev_.clear();
  total_ = 0;
}

void Player::tick(uint32_t now) {
  if (!busy_) return;
  while ((int32_t)(now - nextAt_) >= 0) {
    idx_++;
    if (idx_ >= ev_.size()) {
      stop();
      return;
    }
    down_ = ev_[idx_].down != 0;
    cur_ = ev_[idx_].ch;
    nextAt_ += ev_[idx_].ms;
  }
}

}  // namespace mk
