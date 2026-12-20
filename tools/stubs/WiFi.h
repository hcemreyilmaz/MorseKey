#pragma once
#include "Arduino.h"
#define WIFI_AP 2
#define WIFI_POWER_11dBm 44
struct IPA{ String toString(){return String();} };
struct WiFiC{ void mode(int){} void softAP(const char*,const char*,int,int,int){} void setTxPower(int){} void macAddress(uint8_t*){} IPA softAPIP(){return IPA();} String softAPSSID(){return String();} };
extern WiFiC WiFi;
