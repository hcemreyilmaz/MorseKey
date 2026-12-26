#include "web.h"

#include <WebServer.h>
#include <WiFi.h>

#include "app.h"
#include "config.h"
#include "settings.h"
#include "web_index.h"  // generated from web/index.html by tools/embed_web.py

namespace web {

namespace {

WebServer server(80);

String esc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') {
      o += '\\';
      o += c;
    } else if ((uint8_t)c < 0x20) {
      char b[8];
      snprintf(b, sizeof(b), "\\u%04x", (uint8_t)c);
      o += b;
    } else {
      o += c;
    }
  }
  return o;
}

void sendJson(const String& body, int code = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

void kv(String& j, const char* k, long v) {
  j += '"';
  j += k;
  j += "\":";
  j += v;
  j += ',';
}
void kv(String& j, const char* k, const String& v) {
  j += '"';
  j += k;
  j += "\":\"";
  j += esc(v);
  j += "\",";
}

String settingsJson() {
  const Settings s = app::settings;
  String j = "{";
  kv(j, "wpm", s.wpm);
  kv(j, "mode", s.mode);
  kv(j, "swap", s.swap);
  kv(j, "tone", s.tone);
  kv(j, "volume", s.volume);
  kv(j, "sidetone", s.sidetone);
  kv(j, "audioBridge", s.audioBridge);
  kv(j, "paddleToRig", s.paddleToRig);
  kv(j, "keyActiveHigh", s.keyActiveHigh);
  kv(j, "typeToPc", s.typeToPc);
  kv(j, "layout", s.layout);
  kv(j, "caseMode", s.caseMode);
  kv(j, "turkish", s.turkish);
  for (int i = 0; i < 6; i++) {
    char k[8];
    snprintf(k, sizeof(k), "tr%d", i);
    kv(j, k, String(s.trCode[i]));
  }
  kv(j, "wordGap", s.wordGap10);
  kv(j, "sendWpm", s.sendWpm);
  kv(j, "farn", s.farn);
  kv(j, "paddleAbort", s.paddleAbort);
  kv(j, "callsign", String(s.callsign));
  for (int i = 0; i < MACRO_COUNT; i++) {
    char k[8];
    snprintf(k, sizeof(k), "m%d", i);
    kv(j, k, String(s.macros[i]));
  }
  kv(j, "bleName", String(s.bleName));
  kv(j, "apSsid", String(s.apSsid));
  kv(j, "apPass", String(s.apPass));
  kv(j, "fw", String(FW_VERSION));
  j += "\"ok\":true}";
  return j;
}

// ---- form helpers -------------------------------------------------------------
bool argInt(const char* n, long lo, long hi, long& out) {
  if (!server.hasArg(n)) return false;
  out = constrain(server.arg(n).toInt(), lo, hi);
  return true;
}
bool argBool(const char* n, bool& out) {
  if (!server.hasArg(n)) return false;
  String v = server.arg(n);
  out = (v == "1" || v == "true" || v == "on");
  return true;
}
void argStr(const char* n, char* dst, size_t cap, bool upper = false) {
  if (!server.hasArg(n)) return;
  String v = server.arg(n);
  v.trim();
  if (upper) v.toUpperCase();
  strncpy(dst, v.c_str(), cap - 1);
  dst[cap - 1] = 0;
}

void handleSetSettings() {
  Settings n = app::settings;
  const Settings old = n;
  long v;
  bool b;
  if (argInt("wpm", 5, 50, v)) n.wpm = v;
  if (argInt("mode", 0, 2, v)) n.mode = v;
  if (argBool("swap", b)) n.swap = b;
  if (argInt("tone", 200, 1500, v)) n.tone = v;
  if (argInt("volume", 0, 100, v)) n.volume = v;
  if (argBool("sidetone", b)) n.sidetone = b;
  if (argBool("audioBridge", b)) n.audioBridge = b;
  if (argBool("paddleToRig", b)) n.paddleToRig = b;
  if (argBool("keyActiveHigh", b)) n.keyActiveHigh = b;
  if (argBool("typeToPc", b)) n.typeToPc = b;
  if (argInt("layout", 0, 2, v)) n.layout = v;
  if (argInt("caseMode", 0, 1, v)) n.caseMode = v;
  if (argBool("turkish", b)) n.turkish = b;
  for (int i = 0; i < 6; i++) {
    char k[8];
    snprintf(k, sizeof(k), "tr%d", i);
    argStr(k, n.trCode[i], sizeof(n.trCode[i]));
  }
  if (argInt("wordGap", 30, 100, v)) n.wordGap10 = v;
  if (argInt("sendWpm", 5, 50, v)) n.sendWpm = v;
  if (argInt("farn", 100, 400, v)) n.farn = v;
  if (argBool("paddleAbort", b)) n.paddleAbort = b;
  argStr("callsign", n.callsign, sizeof(n.callsign), true);
  for (int i = 0; i < MACRO_COUNT; i++) {
    char k[8];
    snprintf(k, sizeof(k), "m%d", i);
    argStr(k, n.macros[i], sizeof(n.macros[i]));
  }
  argStr("bleName", n.bleName, sizeof(n.bleName));
  argStr("apSsid", n.apSsid, sizeof(n.apSsid));
  argStr("apPass", n.apPass, sizeof(n.apPass));
  if (strlen(n.apPass) < 8) strncpy(n.apPass, old.apPass, sizeof(n.apPass));  // WPA2 needs >= 8
  if (n.bleName[0] == 0) strncpy(n.bleName, old.bleName, sizeof(n.bleName));

  app::applySettings(n);
  settingsSave(app::settings);

  bool reboot = strcmp(n.bleName, old.bleName) || strcmp(n.apSsid, old.apSsid) ||
                strcmp(n.apPass, old.apPass);
  sendJson(String("{\"ok\":true,\"reboot\":") + (reboot ? "true" : "false") + "}");
}

void handleState() {
  app::Status st = app::status();
  String j = "{";
  kv(j, "ble", st.ble);
  kv(j, "caps", st.caps);
  kv(j, "playing", st.playing);
  kv(j, "elapsed", st.elapsedMs);
  kv(j, "total", st.totalMs);
  kv(j, "wpm", st.wpm);
  kv(j, "seq", st.seq);
  kv(j, "ssid", WiFi.softAPSSID());
  kv(j, "fw", String(FW_VERSION));
  j += "\"ok\":true}";
  sendJson(j);
}

void handleRx() {
  uint32_t since = server.hasArg("since") ? (uint32_t)server.arg("since").toInt() : 0;
  String text;
  bool reset;
  uint32_t total = app::textSince(since, text, reset);
  String j = "{\"seq\":";
  j += total;
  j += ",\"reset\":";
  j += reset ? "true" : "false";
  j += ",\"text\":\"";
  j += esc(text);
  j += "\"}";
  sendJson(j);
}

void handleSend() {
  String text = server.arg("text");
  long wpm = 0;
  argInt("wpm", 5, 50, wpm);
  bool ok = text.length() > 0 && app::sendMessage(text, (int)wpm);
  sendJson(String("{\"ok\":") + (ok ? "true" : "false") + "}");
}

void ok() { sendJson("{\"ok\":true}"); }

}  // namespace

void begin() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html", (PGM_P)WEB_INDEX_GZ, WEB_INDEX_GZ_LEN);
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/settings", HTTP_GET, []() { sendJson(settingsJson()); });
  server.on("/api/settings", HTTP_POST, handleSetSettings);
  server.on("/api/rx", HTTP_GET, handleRx);
  server.on("/api/send", HTTP_POST, handleSend);
  server.on("/api/stop", HTTP_POST, []() { app::stopMessage(); ok(); });
  server.on("/api/kbdtest", HTTP_POST, []() { app::typeTest(); ok(); });
  server.on("/api/unpair", HTTP_POST, []() { app::unpair(); ok(); });
  server.on("/api/reboot", HTTP_POST, []() {
    ok();
    delay(300);
    ESP.restart();
  });
  server.on("/api/factory", HTTP_POST, []() {
    settingsErase();
    ok();
    delay(300);
    ESP.restart();
  });
  // Phones probe these to detect captive portals; answer quietly.
  server.on("/generate_204", HTTP_GET, []() { server.send(204); });
  server.on("/hotspot-detect.html", HTTP_GET, []() { server.send(200, "text/html", "Success"); });
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void handle() { server.handleClient(); }

}  // namespace web
