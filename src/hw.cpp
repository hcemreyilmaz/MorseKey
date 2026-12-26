#include "hw.h"

#include <Arduino.h>
#include <driver/ledc.h>

#include "config.h"

namespace hw {

namespace {
// Sidetone: two LEDC channels on one timer. Channel A drives GPIO7. Channel B
// drives PIN_SIDETONE2 with the same pulse half a period later (bridge mode),
// or stays low so that pin can serve as the piezo's ground (normal mode).
// With a piezo between the two pins it then sees +3.3 V and -3.3 V pulses,
// twice the swing of one pin (about +6 dB).
const ledc_mode_t LS = LEDC_LOW_SPEED_MODE;
const ledc_timer_t TMR = LEDC_TIMER_0;
const ledc_channel_t CH_A = LEDC_CHANNEL_0, CH_B = LEDC_CHANNEL_1;
const int LEDC_BITS = 10;                // lets the tone go down to ~100 Hz
const int HALF = 1 << (LEDC_BITS - 1);   // half a period in counts
const int MAX_DUTY = HALF - 1;           // ~50 % duty = loudest; B ends before the wrap

bool g_activeHigh = true;
bool g_bridge = false;
uint16_t g_tone = 600;
int g_maxDuty = 100;
int g_amp = 0;       // current envelope value 0..g_maxDuty
bool g_toneOn = false;
bool g_ledcReady = false;

void ledcStart(uint16_t f) {
  if (g_ledcReady) {
    ledc_set_freq(LS, TMR, f);
    return;
  }
  ledc_timer_config_t t = {};
  t.speed_mode = LS;
  t.duty_resolution = (ledc_timer_bit_t)LEDC_BITS;
  t.timer_num = TMR;
  t.freq_hz = f;
  t.clk_cfg = LEDC_AUTO_CLK;
  ledc_timer_config(&t);
  const int pins[2] = {PIN_SIDETONE, PIN_SIDETONE2};
  const ledc_channel_t chs[2] = {CH_A, CH_B};
  for (int i = 0; i < 2; i++) {
    ledc_channel_config_t c = {};
    c.gpio_num = pins[i];
    c.speed_mode = LS;
    c.channel = chs[i];
    c.intr_type = LEDC_INTR_DISABLE;
    c.timer_sel = TMR;
    c.duty = 0;
    c.hpoint = 0;
    ledc_channel_config(&c);
  }
  g_ledcReady = true;
}

void ledcDuty(int d) {
  ledc_set_duty_with_hpoint(LS, CH_A, d, 0);
  ledc_update_duty(LS, CH_A);
  ledc_set_duty_with_hpoint(LS, CH_B, g_bridge ? d : 0, HALF);
  ledc_update_duty(LS, CH_B);
}

void computeVolume(uint8_t vol) {
  // Roughly logarithmic feel: quadratic curve, never completely silent above 0.
  long v = vol;
  g_maxDuty = (vol == 0) ? 0 : (int)(2 + (MAX_DUTY - 2) * v * v / 10000L);
}
}  // namespace

void begin(const Settings& s) {
  pinMode(PIN_DIT, INPUT_PULLUP);
  pinMode(PIN_DAH, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_KEY_OUT, OUTPUT);
  pinMode(PIN_KEY_OUT2, OUTPUT);
  digitalWrite(PIN_KEY_OUT2, LOW);
  pinMode(PIN_LED, OUTPUT);
  setLed(false);
  applySettings(s);
  setKey(false);
}

void applySettings(const Settings& s) {
  g_activeHigh = s.keyActiveHigh;
  g_bridge = s.audioBridge;
  g_tone = s.tone < 100 ? 100 : (s.tone > 3000 ? 3000 : s.tone);
  computeVolume(s.volume);
  ledcStart(g_tone);
  ledcDuty(0);
  g_amp = 0;
  setKey(false);
}

bool readDit() { return digitalRead(PIN_DIT) == LOW; }
bool readDah() { return digitalRead(PIN_DAH) == LOW; }
bool buttonPressed() { return digitalRead(PIN_BUTTON) == LOW; }

void setKey(bool down) {
  digitalWrite(PIN_KEY_OUT, (down == g_activeHigh) ? HIGH : LOW);
}

void setSidetone(bool on) { g_toneOn = on; }

// Raised edge of ~6 ms on both sides removes the key clicks that make
// plain on/off beeps tiring to listen to.
void tickAudio() {
  const int step = g_maxDuty / 6 > 0 ? g_maxDuty / 6 : 1;
  if (g_toneOn) {
    if (g_amp < g_maxDuty) g_amp += step;
    if (g_amp > g_maxDuty) g_amp = g_maxDuty;
  } else {
    if (g_amp > 0) g_amp -= step;
    if (g_amp < 0) g_amp = 0;
  }
  ledcDuty(g_amp);
}

void setLed(bool on) {
#if LED_ACTIVE_LOW
  digitalWrite(PIN_LED, on ? LOW : HIGH);
#else
  digitalWrite(PIN_LED, on ? HIGH : LOW);
#endif
}

}  // namespace hw
