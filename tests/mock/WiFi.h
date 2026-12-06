#pragma once
#include "Arduino.h"
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
struct IPAddress {int v=0;bool operator!=(const IPAddress&a)const{return v!=a.v;}String toString()const{return "192.168.4.1";}};
struct WifiStub{void persistent(bool){}void mode(int){}void setAutoReconnect(bool){}bool softAP(const char*,const char*){return true;}IPAddress softAPIP(){return {};}IPAddress localIP(){return {};}int connection=0;int status(){return connection;}int RSSI(){return -61;}void disconnect(bool,bool){}void begin(const char*,const char*){}};inline WifiStub WiFi;
