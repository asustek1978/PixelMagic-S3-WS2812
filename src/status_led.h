#pragma once
#include <esp_cpu.h>
#include <soc/soc.h>
#include <soc/gpio_reg.h>
// YD-ESP32-23 V1.3: one WS2812-compatible pixel on GPIO48; RGB jumper must be closed.
// Direct GPIO waveform for a single pixel: do not claim a second RMT driver or
// add this LED to FastLED's matrix controller (brightness/current coupling).
// Interrupts masked only for the 24-bit (~30 us) transmission, latch outside.
constexpr uint8_t STATUS_PIN=48;
static portMUX_TYPE statusMux=portMUX_INITIALIZER_UNLOCKED;
static uint32_t statusLastRGB=0xffffffffUL;
static const char* statusLabel="STARTING";
static void IRAM_ATTR statusWriteBits(uint32_t grb,uint32_t period,uint32_t zeroHigh,uint32_t oneHigh){
  constexpr uint32_t mask=1UL<<(STATUS_PIN-32);
  portENTER_CRITICAL(&statusMux);
  for(int bit=23;bit>=0;--bit){
    const uint32_t high=(grb&(1UL<<bit))?oneHigh:zeroHigh;
    REG_WRITE(GPIO_OUT1_W1TS_REG,mask);
    uint32_t start=esp_cpu_get_ccount();
    while(uint32_t(esp_cpu_get_ccount()-start)<high){}
    REG_WRITE(GPIO_OUT1_W1TC_REG,mask);
    while(uint32_t(esp_cpu_get_ccount()-start)<period){}
  }
  portEXIT_CRITICAL(&statusMux);
}
static void statusRGB(uint8_t r,uint8_t g,uint8_t b){
  uint32_t rgb=(uint32_t(g)<<16)|(uint32_t(r)<<8)|b;if(rgb==statusLastRGB)return;
  uint32_t mhz=ESP.getCpuFreqMHz();if(!mhz)return;
  statusWriteBits(rgb,mhz*1250/1000,mhz*350/1000,mhz*700/1000);
  delayMicroseconds(300);statusLastRGB=rgb;
}
void setStatusLED(bool enabled){if(statusEnabled==enabled)return;statusEnabled=enabled;if(prefsOK)prefs.putBool("statusLED",enabled);}
void setStatusOptions(uint8_t brightness,bool night){if(statusBrightness!=brightness||statusNight!=night){statusBrightness=brightness;statusNight=night;if(prefsOK){prefs.putUChar("rgbBright",brightness);prefs.putBool("rgbNight",night);}}}
void statusBegin(){pinMode(STATUS_PIN,OUTPUT);digitalWrite(STATUS_PIN,LOW);delayMicroseconds(300);statusEnabled=prefsOK?prefs.getBool("statusLED",true):true;statusBrightness=prefsOK?prefs.getUChar("rgbBright",2):2;if(statusBrightness<1||statusBrightness>20)statusBrightness=2;statusNight=prefsOK?prefs.getBool("rgbNight",true):true;statusRGB(0,0,0);}
void statusTick(){
  const uint32_t now=millis();uint8_t r=0,g=0,b=0;bool pulse=true;
  if(!statusEnabled){statusLabel="DISABLED";pulse=false;}
  else if(ota.active||rebootPending){statusLabel="OTA";r=14;b=16;pulse=false;}
  else if(outputLocked()){statusLabel="PROTECTION";r=20;pulse=(now%500<250);}
  else if(isfinite(diagTemp)&&diagTemp>=75){statusLabel="TEMP_WARN";r=20;pulse=(now%500<250);}
  else if(diagHeap&&diagHeap<20000){statusLabel="HEAP_WARN";r=20;pulse=(now%1000<500);}
  else if(statusNight&&mode==OFF&&schedule.enabled&&clockValid()&&haveEvent&&!appliedOn){statusLabel="NIGHT";pulse=false;}
  else if(staSsid.length()&&WiFi.status()!=WL_CONNECTED){statusLabel="WIFI_WAIT";r=16;g=5;pulse=(now%1000<500);}
  else if(mqttSettings.enabled&&!mqttConnected.load()){statusLabel="MQTT_WAIT";r=16;b=14;pulse=(now%1000<500);}
  else if(schedule.enabled&&!clockValid()){statusLabel="TIME_WAIT";g=12;b=16;pulse=(now%1000<500);}
  else if(!staSsid.length()){statusLabel="AP_ONLY";b=14;pulse=(now%2000<300);}
  else if(mode==OFF){statusLabel="STANDBY";g=9;pulse=(now%3000<150);}
  else {statusLabel="OK";g=12;pulse=true;}
  if(!pulse && statusEnabled && strcmp(statusLabel,"OTA")!=0)r=g=b=0;
  uint8_t peak=max(r,max(g,b));if(peak){uint16_t limit=(uint16_t(statusBrightness)*255+50)/100;bool warning=!strcmp(statusLabel,"PROTECTION")||!strcmp(statusLabel,"TEMP_WARN")||!strcmp(statusLabel,"HEAP_WARN");if(warning)limit=max(uint16_t(13),limit);r=(r*limit+peak/2)/peak;g=(g*limit+peak/2)/peak;b=(b*limit+peak/2)/peak;}
  statusRGB(r,g,b);
}
void appendStatusLED(String &s){s+=",\"statusLED\":";s+=(statusEnabled?"true":"false");s+=",\"statusLEDState\":";s+=quoteJSON(statusLabel);s+=",\"statusBrightness\":";s+=unsigned(statusBrightness);s+=",\"statusNight\":";s+=(statusNight?"true":"false");}
