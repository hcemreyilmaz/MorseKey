// MorseKey - iambic paddle -> BLE keyboard + morse sender, configured over WiFi.
#include <Arduino.h>
#include <WiFi.h>

#include "app.h"
#include "config.h"
#include "hw.h"
#include "settings.h"
#include "web.h"

static void startAccessPoint() {
  Settings s = app::settings;
  if (s.apSsid[0] == 0) {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(s.apSsid, sizeof(s.apSsid), "MorseKey-%02X%02X", mac[4], mac[5]);
    app::settings = s;
    settingsSave(s);
  }
  WiFi.mode(WIFI_AP);
  // channel 6, visible, max 4 clients
  WiFi.softAP(s.apSsid, s.apPass, 6, 0, 4);
  // Lower TX power: plenty for a phone next to the device, kinder to BLE.
  WiFi.setTxPower(WIFI_POWER_11dBm);
  Serial.printf("AP \"%s\"  http://%s/\n", s.apSsid, WiFi.softAPIP().toString().c_str());
}

// Hold the BOOT button for 5 s while running: reset WiFi name/password to defaults.
static void checkResetButton() {
  static uint32_t since = 0;
  if (!hw::buttonPressed()) {
    since = 0;
    return;
  }
  if (since == 0) since = millis();
  if (millis() - since > 5000) {
    Settings s = app::settings;
    s.apSsid[0] = 0;
    strncpy(s.apPass, AP_DEFAULT_PASS, sizeof(s.apPass) - 1);
    settingsSave(s);
    for (int i = 0; i < 6; i++) {  // blink to confirm
      hw::setLed(i % 2 == 0);
      delay(120);
    }
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(FW_NAME " " FW_VERSION);
  app::begin();
  startAccessPoint();
  web::begin();
}

void loop() {
  web::handle();
  checkResetButton();
  delay(2);
}
