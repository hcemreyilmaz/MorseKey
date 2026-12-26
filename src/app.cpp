#include "app.h"

#include <string>

#include "ble_kbd.h"
#include "config.h"
#include "decoder.h"
#include "hw.h"
#include "kbd_layout.h"
#include "keyer.h"
#include "morse_table.h"
#include "player.h"

namespace app {

Settings settings;

namespace {

SemaphoreHandle_t g_mtx;
QueueHandle_t g_typeQ;

mk::MorseTable g_table;
mk::Keyer g_keyer;
mk::Decoder g_dec;
mk::Player g_player;
mk::Debounce g_dbDit(5), g_dbDah(5);

bool g_prevPad = false;
uint32_t g_playStart = 0;

char g_buf[TEXT_BUF_SIZE];
uint32_t g_total = 0;

void textAppend(const char* s, size_t n) {
  for (size_t i = 0; i < n; i++) g_buf[(g_total + i) % TEXT_BUF_SIZE] = s[i];
  g_total += n;
}

// Decoder output -> web text + PC keyboard queue. Called with the lock held.
void onDecoded(uint32_t cp, void*) {
  char u[8];
  if (cp == mk::CP_UNKNOWN) {
    textAppend("#", 1);
    return;
  }
  uint32_t out = (settings.caseMode == 1) ? mk::MorseTable::lower(cp) : cp;
  size_t n = mk::utf8Encode(out, u);
  textAppend(u, n);  // backspace (0x08) is handled by the web page
  if (settings.typeToPc) xQueueSend(g_typeQ, &out, 0);
}

void queueString(const char* s) {
  while (*s) {
    uint32_t cp = mk::utf8Next(s);
    if (cp == 0) break;
    xQueueSend(g_typeQ, &cp, pdMS_TO_TICKS(50));
  }
}

void configureCore(const Settings& s) {
  g_table.setTurkish(s.turkish);
  for (int i = 0; i < mk::TR_COUNT; i++) g_table.setTrCode(i, "");  // avoid transient clashes
  for (int i = 0; i < mk::TR_COUNT; i++) g_table.setTrCode(i, s.trCode[i]);

  g_keyer.configure(s.wpm, (mk::KeyMode)s.mode, s.swap);
  g_keyer.reset();
  g_dec.setFixedUnit(s.mode == 2 ? 0 : g_keyer.ditMs());
  g_dec.setWordGapUnits(s.wordGap10 / 10.0f);
  g_dec.reset();
  g_player.configure(s.sendWpm, s.farn, &g_table);
  hw::applySettings(s);
}

void step(uint32_t now) {
  bool d = g_dbDit.update(hw::readDit(), now);
  bool h = g_dbDah.update(hw::readDah(), now);

  if (g_player.busy() && (d || h) && settings.paddleAbort) g_player.stop();
  g_player.tick(now);

  bool padDown = false;
  if (g_player.busy()) {
    g_keyer.tick(now, false, false);  // paddle ignored while a message is sent
  } else {
    g_keyer.tick(now, d, h);
    padDown = g_keyer.keyDown();
  }
  if (padDown != g_prevPad) {
    g_prevPad = padDown;
    g_dec.onKey(padDown, now);
  }
  g_dec.poll(now);

  bool playDown = g_player.keyDown();
  hw::setKey((padDown && settings.paddleToRig) || playDown);
  hw::setSidetone((padDown || playDown) && settings.sidetone);
  hw::tickAudio();

  // LED: follows the key; slow blink while no PC is connected.
  bool led = padDown || playDown || (!ble::connected() && (now % 1500) < 80);
  hw::setLed(led);
}

void controlTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&last, 1);
    xSemaphoreTake(g_mtx, portMAX_DELAY);
    step(millis());
    xSemaphoreGive(g_mtx);
  }
}

void typeTask(void*) {
  uint32_t cp;
  for (;;) {
    if (xQueueReceive(g_typeQ, &cp, portMAX_DELAY) != pdTRUE) continue;
    if (!ble::connected()) continue;
    xSemaphoreTake(g_mtx, portMAX_DELAY);
    const mk::Layout layout = (mk::Layout)settings.layout;
    xSemaphoreGive(g_mtx);
    mk::KeyStroke ks = mk::mapChar(layout, cp, ble::capsLock());
    if (ks.usage) ble::tap(ks.usage, ks.mods);
  }
}

}  // namespace

void begin() {
  g_mtx = xSemaphoreCreateMutex();
  g_typeQ = xQueueCreate(96, sizeof(uint32_t));

  settingsLoad(settings);
  hw::begin(settings);

  g_dec.setEmit(onDecoded, nullptr);
  g_dec.setTable(&g_table);
  configureCore(settings);

  ble::begin(settings.bleName);

  // The keyer runs every millisecond and needs only a few microseconds, so it
  // can sit above the TCP/IP stack (18) and the web server: element timing
  // then only yields to the WiFi driver and the BLE stack (21 and up).
  xTaskCreate(controlTask, "keyer", 4096, nullptr, configMAX_PRIORITIES - 6, nullptr);
  xTaskCreate(typeTask, "typer", 4096, nullptr, 3, nullptr);
}

void applySettings(const Settings& in) {
  Settings s = in;
  s.wpm = constrain(s.wpm, 5, 50);
  s.mode = s.mode > 2 ? 1 : s.mode;
  s.tone = constrain(s.tone, 200, 1500);
  s.volume = constrain(s.volume, 0, 100);
  s.layout = s.layout > 2 ? 1 : s.layout;
  s.caseMode = s.caseMode > 1 ? 0 : s.caseMode;
  s.wordGap10 = constrain(s.wordGap10, 30, 100);
  s.sendWpm = constrain(s.sendWpm, 5, 50);
  s.farn = constrain(s.farn, 100, 400);
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  settings = s;
  configureCore(settings);
  xSemaphoreGive(g_mtx);
}

bool sendMessage(const String& textIn, int wpmOverride) {
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  String call = settings.callsign;
  xSemaphoreGive(g_mtx);
  call.toUpperCase();
  String text = textIn;
  text.replace("{CALL}", call);
  text.replace("{call}", call);
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  int wpm = wpmOverride > 0 ? constrain(wpmOverride, 5, 50) : settings.sendWpm;
  g_player.configure((uint8_t)wpm, settings.farn, &g_table);
  g_keyer.reset();
  bool ok = g_player.start(text.c_str(), millis());
  g_playStart = millis();
  xSemaphoreGive(g_mtx);
  return ok;
}

void stopMessage() {
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  g_player.stop();
  xSemaphoreGive(g_mtx);
}

Status status() {
  Status st;
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  st.ble = ble::connected();
  st.caps = ble::capsLock();
  st.playing = g_player.busy();
  st.totalMs = g_player.durationMs();
  st.elapsedMs = st.playing ? (millis() - g_playStart) : 0;
  st.wpm = g_dec.estimatedWpm();
  st.seq = g_total;
  xSemaphoreGive(g_mtx);
  return st;
}

uint32_t textSince(uint32_t since, String& out, bool& reset) {
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  uint32_t total = g_total;
  reset = false;
  uint32_t from = since;
  if (since > total) {  // device restarted
    reset = true;
    from = total > TEXT_BUF_SIZE ? total - TEXT_BUF_SIZE : 0;
  } else if (total - since > TEXT_BUF_SIZE) {  // caller fell behind
    reset = true;
    from = total - TEXT_BUF_SIZE;
  }
  out = "";
  out.reserve(total - from + 1);
  for (uint32_t i = from; i < total; i++) {
    char c = g_buf[i % TEXT_BUF_SIZE];
    // after an overrun skip the tail of a cut UTF-8 sequence
    if (reset && out.length() == 0 && ((uint8_t)c & 0xC0) == 0x80) continue;
    out += c;
  }
  xSemaphoreGive(g_mtx);
  return total;
}

void typeTest() {
  xSemaphoreTake(g_mtx, portMAX_DELAY);
  const bool turkish = settings.turkish;
  xSemaphoreGive(g_mtx);
  queueString("abcdefghijklmnopqrstuvwxyz 0123456789 .,?/-=+:;!&'()@$%");
  if (turkish) queueString(" \xC3\xA7\xC4\x9F\xC4\xB1\xC3\xB6\xC5\x9F\xC3\xBC");
  queueString(" ABCDEFGHIJKLMNOPQRSTUVWXYZ");
}

void unpair() { ble::clearBonds(); }

}  // namespace app
