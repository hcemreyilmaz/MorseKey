#pragma once
#include "Arduino.h"
#include <functional>
enum HTTPMethod{HTTP_GET,HTTP_POST};
struct WebServer{
 WebServer(int){} typedef std::function<void()> H;
 void on(const char*,HTTPMethod,H){} void onNotFound(H){} void begin(){} void handleClient(){}
 bool hasArg(const char*){return false;} String arg(const char*){return String();}
 void sendHeader(const char*,const char*){} void send(int,const char* =nullptr,const String& =String()){}
 void send(int,const char*,const char*){} void send_P(int,const char*,const char*,size_t){}
};
