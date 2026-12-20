#include "ble_kbd.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

namespace ble {

namespace {

const uint8_t REPORT_ID = 1;

// Standard boot-compatible keyboard: 1 modifier byte, 1 reserved, 6 keys,
// 5 LED bits (Caps Lock etc.) coming back from the host.
const uint8_t kReportMap[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, REPORT_ID,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
    0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05, 0x91, 0x02,
    0x95, 0x01, 0x75, 0x03, 0x91, 0x01,
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
    0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
    0xC0};

NimBLEHIDDevice* g_hid = nullptr;
NimBLECharacteristic* g_input = nullptr;
NimBLECharacteristic* g_output = nullptr;
volatile bool g_connected = false;
volatile bool g_caps = false;

class ServerCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*) override { g_connected = true; }
  void onDisconnect(NimBLEServer*) override {
    g_connected = false;
    g_caps = false;
    NimBLEDevice::startAdvertising();
  }
};

class LedCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c) override {
    std::string v = c->getValue();
    if (!v.empty()) g_caps = (v[0] & 0x02) != 0;  // bit 1 = Caps Lock
  }
};

void send(uint8_t mods, uint8_t usage) {
  uint8_t r[8] = {mods, 0, usage, 0, 0, 0, 0, 0};
  g_input->setValue(r, sizeof(r));
  g_input->notify();
}

}  // namespace

void begin(const char* deviceName) {
  NimBLEDevice::init(deviceName);
  NimBLEDevice::setSecurityAuth(true, false, true);       // bonding, no MITM, LE secure
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);  // "just works" pairing

  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCb());

  g_hid = new NimBLEHIDDevice(server);
  g_input = g_hid->inputReport(REPORT_ID);
  g_output = g_hid->outputReport(REPORT_ID);
  g_output->setCallbacks(new LedCb());

  g_hid->manufacturer()->setValue("MorseKey");
  g_hid->pnp(0x02, 0xE502, 0xA111, 0x0210);
  g_hid->hidInfo(0x00, 0x01);
  g_hid->reportMap((uint8_t*)kReportMap, sizeof(kReportMap));
  g_hid->startServices();
  g_hid->setBatteryLevel(100);

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->setAppearance(0x03C1);  // keyboard
  adv->addServiceUUID(g_hid->hidService()->getUUID());
  adv->start();
}

bool connected() { return g_connected; }
bool capsLock() { return g_caps; }

void tap(uint8_t usage, uint8_t mods) {
  if (!g_connected || !g_input) return;
  send(mods, usage);
  vTaskDelay(pdMS_TO_TICKS(10));
  send(0, 0);
  vTaskDelay(pdMS_TO_TICKS(10));
}

void clearBonds() { NimBLEDevice::deleteAllBonds(); }

}  // namespace ble
