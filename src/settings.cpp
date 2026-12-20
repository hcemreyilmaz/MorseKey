#include "settings.h"

#include <Preferences.h>
#include <string.h>

static const char* NS = "morsekey";

static const char* kDefaultMacros[MACRO_COUNT] = {
    "CQ CQ CQ DE {CALL} {CALL} PSE K",
    "{CALL}",
    "DE {CALL} K",
    "R R TNX FER CALL 73 <SK>",
    "QRZ?",
    "AGN PSE",
    "TU 73 <SK>",
    "QRL?",
};

static void copyStr(char* dst, size_t cap, const String& v) {
  strncpy(dst, v.c_str(), cap - 1);
  dst[cap - 1] = 0;
}

void settingsDefaults(Settings& s) {
  memset(&s, 0, sizeof(s));
  s.wpm = 20;
  s.mode = 1;
  s.swap = false;
  s.tone = 600;
  s.volume = 40;
  s.sidetone = true;
  s.paddleToRig = true;
  s.keyActiveHigh = true;
  s.typeToPc = true;
  s.layout = 1;  // Turkish Q is the most common layout in Turkey
  s.caseMode = 0;
  s.turkish = false;
  const char* tr[6] = {"-.-..", "--.-.", "", "---.", ".--..", "..--"};
  for (int i = 0; i < 6; i++) strncpy(s.trCode[i], tr[i], 8);
  s.wordGap10 = 50;
  s.sendWpm = 20;
  s.farn = 100;
  s.paddleAbort = true;
  for (int i = 0; i < MACRO_COUNT; i++) strncpy(s.macros[i], kDefaultMacros[i], MACRO_LEN);
  strncpy(s.bleName, BLE_DEFAULT_NAME, sizeof(s.bleName) - 1);
  // AP name gets the chip id appended in app.cpp when empty.
  s.apSsid[0] = 0;
  strncpy(s.apPass, AP_DEFAULT_PASS, sizeof(s.apPass) - 1);
}

void settingsLoad(Settings& s) {
  settingsDefaults(s);
  Preferences p;
  if (!p.begin(NS, true)) return;
  s.wpm = p.getUChar("wpm", s.wpm);
  s.mode = p.getUChar("mode", s.mode);
  s.swap = p.getBool("swap", s.swap);
  s.tone = p.getUShort("tone", s.tone);
  s.volume = p.getUChar("vol", s.volume);
  s.sidetone = p.getBool("sidetone", s.sidetone);
  s.paddleToRig = p.getBool("rig", s.paddleToRig);
  s.keyActiveHigh = p.getBool("keyhigh", s.keyActiveHigh);
  s.typeToPc = p.getBool("typepc", s.typeToPc);
  s.layout = p.getUChar("layout", s.layout);
  s.caseMode = p.getUChar("case", s.caseMode);
  s.turkish = p.getBool("turkish", s.turkish);
  for (int i = 0; i < 6; i++) {
    char k[8];
    snprintf(k, sizeof(k), "tr%d", i);
    if (p.isKey(k)) copyStr(s.trCode[i], sizeof(s.trCode[i]), p.getString(k));
  }
  s.wordGap10 = p.getUChar("wgap", s.wordGap10);
  s.sendWpm = p.getUChar("swpm", s.sendWpm);
  // "farn" was stored as one byte by 0.1.0, which cut values above 255.
  if (p.isKey("farn16"))
    s.farn = p.getUShort("farn16", s.farn);
  else if (p.isKey("farn"))
    s.farn = p.getUChar("farn", s.farn);
  s.paddleAbort = p.getBool("abort", s.paddleAbort);
  if (p.isKey("call")) copyStr(s.callsign, sizeof(s.callsign), p.getString("call"));
  for (int i = 0; i < MACRO_COUNT; i++) {
    char k[8];
    snprintf(k, sizeof(k), "m%d", i);
    if (p.isKey(k)) copyStr(s.macros[i], sizeof(s.macros[i]), p.getString(k));
  }
  if (p.isKey("ble")) copyStr(s.bleName, sizeof(s.bleName), p.getString("ble"));
  if (p.isKey("ssid")) copyStr(s.apSsid, sizeof(s.apSsid), p.getString("ssid"));
  if (p.isKey("pass")) copyStr(s.apPass, sizeof(s.apPass), p.getString("pass"));
  p.end();
}

void settingsSave(const Settings& s) {
  Preferences p;
  if (!p.begin(NS, false)) return;
  p.putUChar("wpm", s.wpm);
  p.putUChar("mode", s.mode);
  p.putBool("swap", s.swap);
  p.putUShort("tone", s.tone);
  p.putUChar("vol", s.volume);
  p.putBool("sidetone", s.sidetone);
  p.putBool("rig", s.paddleToRig);
  p.putBool("keyhigh", s.keyActiveHigh);
  p.putBool("typepc", s.typeToPc);
  p.putUChar("layout", s.layout);
  p.putUChar("case", s.caseMode);
  p.putBool("turkish", s.turkish);
  for (int i = 0; i < 6; i++) {
    char k[8];
    snprintf(k, sizeof(k), "tr%d", i);
    p.putString(k, s.trCode[i]);
  }
  p.putUChar("wgap", s.wordGap10);
  p.putUChar("swpm", s.sendWpm);
  p.putUShort("farn16", s.farn);
  p.putBool("abort", s.paddleAbort);
  p.putString("call", s.callsign);
  for (int i = 0; i < MACRO_COUNT; i++) {
    char k[8];
    snprintf(k, sizeof(k), "m%d", i);
    p.putString(k, s.macros[i]);
  }
  p.putString("ble", s.bleName);
  p.putString("ssid", s.apSsid);
  p.putString("pass", s.apPass);
  p.end();
}

void settingsErase() {
  Preferences p;
  if (p.begin(NS, false)) {
    p.clear();
    p.end();
  }
}
