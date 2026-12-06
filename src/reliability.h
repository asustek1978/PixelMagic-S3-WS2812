#pragma once
#include <esp_task_wdt.h>
#include <esp_ota_ops.h>
// Watchdog watches the application loop, not a timer that could mask a stalled loop.
static bool bootSettled=false,rollbackPending=false;
static uint8_t bootFailures=0;
static uint32_t recoveryLast=0,healthLast=0;
struct LogRecord{uint32_t up,epoch;char text[80];};
static LogRecord eventLog[48];static uint8_t logHead=0,logCount=0;
static void logEvent(const char *msg){auto &r=eventLog[logHead];r.up=millis()/1000;r.epoch=clockValid()?uint32_t(time(nullptr)):0;snprintf(r.text,sizeof(r.text),"%s",msg);logHead=(logHead+1)%48;if(logCount<48)logCount++;Serial.printf("EVENT %lu: %s\n",(unsigned long)r.up,r.text);}
static void feedWatchdog(){if(wdtReady)esp_task_wdt_reset();}
static bool abnormalReset(){auto r=esp_reset_reason();return r==ESP_RST_PANIC||r==ESP_RST_INT_WDT||r==ESP_RST_TASK_WDT||r==ESP_RST_WDT||r==ESP_RST_BROWNOUT;}
static bool canRollback(){return !ota.active&&!rebootPending&&Update.canRollBack();}
static void reliabilityBegin(){
  if(prefsOK){bootFailures=prefs.getUChar("bootFails92",0);if(abnormalReset())bootFailures=min(255,int(bootFailures)+1);else if(esp_reset_reason()==ESP_RST_POWERON)bootFailures=0;safeMode=bootFailures>=3||prefs.getBool("safe92",false);prefs.putUChar("bootFails92",bootFailures);if(safeMode)prefs.putBool("safe92",true);}
  esp_err_t w=esp_task_wdt_init(60,true);if(w==ESP_OK||w==ESP_ERR_INVALID_STATE){wdtReady=esp_task_wdt_status(nullptr)==ESP_OK||esp_task_wdt_add(nullptr)==ESP_OK;}
  esp_ota_img_states_t st;rollbackPending=esp_ota_get_state_partition(esp_ota_get_running_partition(),&st)==ESP_OK&&st==ESP_OTA_IMG_PENDING_VERIFY;
  logEvent(diagReset());if(!pictureFS)logEvent("LittleFS unavailable or not initialized");if(!prefsOK)logEvent("NVS unavailable");if(!wdtReady)logEvent("Watchdog unavailable");if(safeMode)logEvent("Safe mode: repeated resets");
}
static uint8_t temperatureCap(float temp){return isfinite(temp)&&temp>=75?3:10;}
static void healthCheck(){
  uint8_t cap=temperatureCap(diagTemp);if(cap!=healthCap){healthCap=cap;logEvent(cap==3?"Thermal brightness limit: 3%":"Thermal brightness limit cleared");}
  if(!thermalTrip&&isfinite(diagTemp)&&diagTemp>=85){thermalTrip=true;logEvent("Thermal protection: matrix OFF");select(OFF,scene);}
  if(!heapTrip&&diagHeap&&diagHeap<16000){heapTrip=true;logEvent("Low internal heap: matrix OFF");select(OFF,scene);}
}
static bool clearProtection(){if(matrixConfigError)return false;if(thermalTrip&&(!isfinite(diagTemp)||diagTemp>=70))return false;if(heapTrip&&diagHeap<32000)return false;safeMode=thermalTrip=heapTrip=false;bootFailures=0;if(prefsOK){prefs.putBool("safe92",false);prefs.putUChar("bootFails92",0);}logEvent("Protection cleared manually");resetSchedule();return true;}
static void reliabilityTick(){
  const uint32_t now=millis();feedWatchdog();
  if(now-healthLast>=5000){healthLast=now;healthCheck();}
  static int oldWi=-1,oldMQ=-1,oldFS=-1;static uint32_t oldSync=0;
  int wi=WiFi.status()==WL_CONNECTED,mq=mqttConnected.load(),fs=pictureFS;
  if(wi!=oldWi){oldWi=wi;logEvent(wi?"Wi-Fi connected":"Wi-Fi disconnected");}
  if(mq!=oldMQ){oldMQ=mq;if(mqttSettings.enabled||mq)logEvent(mq?"MQTT connected":"MQTT disconnected");}
  if(fs!=oldFS){oldFS=fs;if(fs)logEvent("LittleFS mounted");}
  if(lastSync!=oldSync){oldSync=lastSync;if(lastSync)logEvent(clockSource==1?"NTP synchronized":"Phone clock synchronized");}
  if(now-recoveryLast>=60000){recoveryLast=now;if(staSsid.length()&&!wi&&!networkPending){logEvent("Wi-Fi reconnect");joinNetwork();}if(mqttSettings.enabled&&wi&&!mq&&mqttClient){logEvent("MQTT reconnect");mqttRestart=true;}}
  if(!bootSettled&&now>=60000){bootSettled=true;if(prefsOK&&!safeMode)prefs.putUChar("bootFails92",0);
    if(rollbackPending){if(safeMode||!prefsOK||!wdtReady||!diagHeap||heapTrip||thermalTrip){logEvent("OTA self-test failed; rollback requested");if(esp_ota_mark_app_invalid_rollback_and_reboot()!=ESP_OK)logEvent("Automatic rollback unavailable");}else if(esp_ota_mark_app_valid_cancel_rollback()==ESP_OK){rollbackPending=false;logEvent("OTA boot confirmed");}}
  }
}
static void appendSystem(String &s){
  s+=",\"system\":{\"deviceName\":";s+=quoteJSON(deviceName);s+=",\"scrollText\":";s+=quoteJSON(scrollText);s+=",\"orientation\":";s+=unsigned(orientation);s+=",\"cap\":";s+=unsigned(brightnessCap);s+=",\"boot\":";s+=unsigned(bootMode);s+=",\"holiday\":";s+=holidayEnabled?"true":"false";s+=",\"safe\":";s+=safeMode?"true":"false";s+=",\"thermalTrip\":";s+=thermalTrip?"true":"false";s+=",\"heapTrip\":";s+=heapTrip?"true":"false";s+=",\"healthCap\":";s+=unsigned(healthCap);s+=",\"watchdog\":";s+=wdtReady?"true":"false";s+=",\"rollback\":";s+=canRollback()?"true":"false";s+=",\"rollbackPending\":";s+=rollbackPending?"true":"false";s+=",\"holidayActive\":";s+=mode==SPECIAL?"true":"false";s+='}';
  s+=",\"sceneOrder\":[";s+=listCSV(sceneOrder,TOTAL_SCENES);s+= "],\"sceneDuration\":[";s+=listCSV(sceneDuration,TOTAL_SCENES);s+= "],\"customNames\":[";for(unsigned i=0;i<PICTURE_COUNT+ANIMATION_COUNT;i++){if(i)s+=',';s+=quoteJSON(customNames[i]);}s+=']';
}
