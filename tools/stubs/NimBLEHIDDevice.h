#pragma once
#include "NimBLEDevice.h"
struct NimBLEHIDDevice{ NimBLEHIDDevice(NimBLEServer*){} NimBLECharacteristic* inputReport(uint8_t){return nullptr;} NimBLECharacteristic* outputReport(uint8_t){return nullptr;}
 NimBLECharacteristic* manufacturer(){return nullptr;} void pnp(uint8_t,uint16_t,uint16_t,uint16_t){} void hidInfo(uint8_t,uint8_t){} void reportMap(uint8_t*,uint16_t){}
 void startServices(){} NimBLEService* hidService(){return nullptr;} void setBatteryLevel(uint8_t){} };
