#pragma once
#include "Arduino.h"
struct Preferences{
 bool begin(const char*,bool){return true;} void end(){} void clear(){} bool isKey(const char*){return true;}
 uint8_t getUChar(const char*,uint8_t d){return d;} bool getBool(const char*,bool d){return d;} uint16_t getUShort(const char*,uint16_t d){return d;}
 String getString(const char*){return String();}
 void putUChar(const char*,uint8_t){} void putBool(const char*,bool){} void putUShort(const char*,uint16_t){} void putString(const char*,const char*){}
};
