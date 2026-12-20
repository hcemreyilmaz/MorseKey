#pragma once
#include "Arduino.h"
#define BLE_HS_IO_NO_INPUT_OUTPUT 3
struct NimBLEUUID{};
struct NimBLEService{ NimBLEUUID getUUID(){return {};} };
struct NimBLECharacteristic;
struct NimBLECharacteristicCallbacks{ virtual ~NimBLECharacteristicCallbacks(){} virtual void onWrite(NimBLECharacteristic*){} };
struct NimBLECharacteristic{ void setValue(const uint8_t*,size_t){} void setValue(const char*){} void notify(){} void setCallbacks(NimBLECharacteristicCallbacks*){} std::string getValue(){return "";} };
struct NimBLEServer;
struct NimBLEServerCallbacks{ virtual ~NimBLEServerCallbacks(){} virtual void onConnect(NimBLEServer*){} virtual void onDisconnect(NimBLEServer*){} };
struct NimBLEAdvertising{ void setAppearance(uint16_t){} void addServiceUUID(NimBLEUUID){} bool start(){return true;} };
struct NimBLEServer{ void setCallbacks(NimBLEServerCallbacks*){} };
struct NimBLEDevice{ static void init(const char*){} static void setSecurityAuth(bool,bool,bool){} static void setSecurityIOCap(int){}
 static NimBLEServer* createServer(){return nullptr;} static NimBLEAdvertising* getAdvertising(){return nullptr;} static void startAdvertising(){} static void deleteAllBonds(){} };
