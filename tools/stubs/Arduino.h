// Minimal Arduino/ESP32 stand-ins so the firmware sources can be syntax-checked on a PC.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <algorithm>
#define PROGMEM
#define PGM_P const char*
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
#define pdMS_TO_TICKS(x) (x)
#define configMAX_PRIORITIES 25
#define portMAX_DELAY 0xFFFFFFFF
#define pdTRUE 1
#define ESP_ARDUINO_VERSION_MAJOR 2
#define constrain(a,lo,hi) ((a)<(lo)?(lo):((a)>(hi)?(hi):(a)))
typedef uint32_t TickType_t; typedef void* SemaphoreHandle_t; typedef void* QueueHandle_t; typedef int BaseType_t;
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return nullptr;}
inline int xSemaphoreTake(SemaphoreHandle_t,uint32_t){return 1;}
inline int xSemaphoreGive(SemaphoreHandle_t){return 1;}
inline QueueHandle_t xQueueCreate(int,int){return nullptr;}
inline int xQueueSend(QueueHandle_t,const void*,uint32_t){return 1;}
inline int xQueueReceive(QueueHandle_t,void*,uint32_t){return 1;}
inline TickType_t xTaskGetTickCount(){return 0;}
inline void vTaskDelayUntil(TickType_t*,uint32_t){}
inline void vTaskDelay(uint32_t){}
inline int xTaskCreate(void(*)(void*),const char*,int,void*,int,void*){return 1;}
inline uint32_t millis(){return 0;}
inline void delay(uint32_t){}
inline void pinMode(int,int){} inline void digitalWrite(int,int){} inline int digitalRead(int){return 1;}
inline void ledcSetup(int,int,int){} inline void ledcAttachPin(int,int){} inline void ledcWrite(int,int){}
struct String : std::string {
  String(){} String(const char* s):std::string(s?s:""){} String(const std::string& s):std::string(s){}
  String(long v):std::string(std::to_string(v)){} String(uint32_t v):std::string(std::to_string(v)){} String(int v):std::string(std::to_string(v)){}
  String(char c):std::string(1,c){}
  const char* c_str() const {return std::string::c_str();} size_t length() const {return size();}
  String& operator+=(const char* s){append(s);return *this;} String& operator+=(char c){push_back(c);return *this;}
  String& operator+=(const String& s){append(s);return *this;} String& operator+=(long v){append(std::to_string(v));return *this;}
  String& operator+=(uint32_t v){append(std::to_string(v));return *this;} String& operator+=(int v){append(std::to_string(v));return *this;}
  String operator+(const char* s) const {String r=*this;r.append(s);return r;}
  String operator+(const String& s) const {String r=*this;r.append(s);return r;}
  void reserve(size_t n){std::string::reserve(n);}
  void replace(const char*,const String&){} void toUpperCase(){} void trim(){} long toInt() const {return 0;}
};
struct SerialC{ void begin(int){} void println(const char*){} template<class...A> void printf(const char*,A...){} };
extern SerialC Serial;
struct EspC{ void restart(){} }; extern EspC ESP;
