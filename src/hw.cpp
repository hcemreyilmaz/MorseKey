#include "hw.h"

#include <Arduino.h>

#include "config.h"

namespace hw {

namespace {
const int LEDC_CH = 0;
const int LEDC_RES = 10;  // 10 bit: lets the tone go down to ~100 Hz
const int FULL = 1 << (LEDC_RES - 1);  // 50 % duty = loudest

bool g_activeHigh = true;
uint16_t g_tone = 600;
int g_maxDuty = 100;
int g_amp = 0;       // current envelope value 0..g_maxDuty
bool g_toneOn = false;
bool g_ledcReady = false;

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
void ledcStart(uint16_t f) {
  if (!g_ledcReady) {
    ledcAttach(PIN_SIDETONE, f, LEDC_RES);
    g_ledcReady = true;
  } else {
    ledcChangeFrequency(PIN_SIDETONE, f, LEDC_RES);
  }
}
void ledcDuty(int d) { ledcWrite(PIN_SIDETONE, d); }
#else
void ledcStart(uint16_t f) {
  ledcSetup(LEDC_CH, f, LEDC_RES);
  if (!g_ledcReady) {
    ledcAttachPin(PIN_SIDETONE, LEDC_CH);
    g_ledcReady = true;
  }
}
void ledcDuty(int d) { ledcWrite(LEDC_CH, d); }
#endif

void computeVolume(uint8_t vol) {
  // Roughly logarithmic feel: quadratic curve, never completely silent above 0.
  long v = vol;
  g_maxDuty = (vol == 0) ? 0 : (int)(2 + (FULL - 2) * v * v / 10000L);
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
