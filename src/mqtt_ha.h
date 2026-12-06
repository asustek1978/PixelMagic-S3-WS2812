#pragma once
#include <mqtt_client.h> // ESP-IDF 4.4, bundled with Arduino-ESP32 2.0.17
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>

// MQTT network I/O runs in ESP-MQTT task; only loop() changes the LED/schedule/NVS state.
struct MqttSettings {bool enabled=false;uint16_t port=1883;String host,user,password;};
MqttSettings mqttSettings;
esp_mqtt_client_handle_t mqttClient=nullptr;
QueueHandle_t mqttQueue=nullptr;
std::atomic<bool> mqttConnected{false},mqttAnnounce{false};
std::atomic<uint32_t> mqttGeneration{0};
struct MqttCommand {uint32_t generation;char key[24];char value[128];};
String mqttID,mqttBase,mqttAvailability,mqttCommandFilter;
bool mqttRestart=false,mqttForceState=false;
uint32_t mqttLastStart=0,mqttLastState=0,mqttLastFull=0,mqttLastAnnounce=0;
String mqttCache[18];
const char* const haEffects[]={"Ёлка","Снеговик","Зимний домик","Дед Мороз","Подарок","Снежинка","Свеча","Салют","2027","Олень","Колокольчик","Ёлочный шар","Леденец","ВДНХ — ракета","Носок с подарками","Спутник","Белый медведь","Рубиновая звезда","Венок","Фонарь","Спасская башня","Поезд","Сани","Сова","Северное сияние","Зимний лес","Морозные узоры","Снежный шар","Камин","Праздничные часы"};
static_assert(sizeof(haEffects)/sizeof(haEffects[0])==SCENES,"MQTT effects match scenes");
const char* const HA_AUTO="Автоплейлист";
const char* const HA_DIAG="Диагностика";
String mqttEffect=HA_AUTO;

bool validMqttHost(const String &host){if(!host.length()||host.length()>253)return false;for(unsigned i=0;i<host.length();i++){char c=host[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'))return false;}return true;}
void loadMqtt(){
  if(prefsOK){mqttSettings.enabled=prefs.getBool("mqEnabled",false);mqttSettings.host=prefs.getString("mqHost","");mqttSettings.port=prefs.getUShort("mqPort",1883);mqttSettings.user=prefs.getString("mqUser","");mqttSettings.password=prefs.getString("mqPass","");}
  if(!validMqttHost(mqttSettings.host)||!mqttSettings.port||mqttSettings.user.length()>128||mqttSettings.password.length()>128||(!mqttSettings.user.length()&&mqttSettings.password.length()))mqttSettings.enabled=false;
  char mac[13];snprintf(mac,sizeof(mac),"%012llx",(unsigned long long)(ESP.getEfuseMac()&0xffffffffffffULL));mqttID=String("pixelmagic_s3_")+mac;mqttBase=String("pixelmagic/")+mac;mqttAvailability=mqttBase+"/availability";mqttCommandFilter=mqttBase+"/set/+";
  mqttQueue=xQueueCreate(24,sizeof(MqttCommand));
}
void saveMqtt(){if(prefsOK){prefs.putBool("mqEnabled",mqttSettings.enabled);prefs.putString("mqHost",mqttSettings.host);prefs.putUShort("mqPort",mqttSettings.port);prefs.putString("mqUser",mqttSettings.user);prefs.putString("mqPass",mqttSettings.password);}}
void appendMqttState(String &s){
  s+=",\"mqttEnabled\":";s+=(mqttSettings.enabled?"true":"false");s+=",\"mqttConnected\":";s+=(mqttConnected.load()&&!mqttRestart?"true":"false");s+=",\"mqttHost\":";s+=quoteJSON(mqttSettings.host);s+=",\"mqttPort\":";s+=unsigned(mqttSettings.port);s+=",\"mqttUser\":";s+=quoteJSON(mqttSettings.user);s+=",\"mqttPasswordSet\":";s+=(mqttSettings.password.length()?"true":"false");s+=",\"mqttBase\":";s+=quoteJSON(mqttBase);
  s+=",\"mqttStatus\":";s+=quoteJSON(!mqttSettings.enabled?String("disabled"):!mqttQueue?String("error"):WiFi.status()!=WL_CONNECTED?String("wifi"):mqttConnected.load()&&!mqttRestart?String("online"):String("connecting"));
}
void mqttEvent(void*,esp_event_base_t,int32_t id,void* data){
  auto e=static_cast<esp_mqtt_event_handle_t>(data);
  if(id==MQTT_EVENT_CONNECTED){
    ++mqttGeneration;
    int a=esp_mqtt_client_subscribe(e->client,mqttCommandFilter.c_str(),0),b=esp_mqtt_client_subscribe(e->client,"homeassistant/status",0);
    mqttConnected.store(a>=0&&b>=0);mqttAnnounce.store(true);return;
  }
  if(id==MQTT_EVENT_DISCONNECTED||id==MQTT_EVENT_ERROR){mqttConnected.store(false);++mqttGeneration;return;}
  if(id!=MQTT_EVENT_DATA||!e->topic||!e->data||!mqttConnected.load()||e->current_data_offset||e->data_len!=e->total_data_len||e->topic_len<=0||e->data_len<=0||e->data_len>=128)return;
  if(e->topic_len==20&&!memcmp(e->topic,"homeassistant/status",20)){if(e->data_len==6&&!memcmp(e->data,"online",6))mqttAnnounce.store(true);return;}
  // Retained commands from a previous session must never turn on the lamp.
  if(e->retain||memchr(e->data,0,e->data_len)||!mqttQueue)return;
  size_t baseLen=mqttBase.length();if(size_t(e->topic_len)<=baseLen+5||memcmp(e->topic,mqttBase.c_str(),baseLen)||memcmp(e->topic+baseLen,"/set/",5))return;
  size_t keyLen=e->topic_len-baseLen-5;if(keyLen>=sizeof(MqttCommand::key)||memchr(e->topic+baseLen+5,'/',keyLen)||memchr(e->topic+baseLen+5,0,keyLen))return;
  MqttCommand cmd{};cmd.generation=mqttGeneration.load();memcpy(cmd.key,e->topic+baseLen+5,keyLen);memcpy(cmd.value,e->data,e->data_len);xQueueSend(mqttQueue,&cmd,0);
}
bool mqttSend(const String &topic,const String &value){return mqttClient&&mqttConnected.load()&&esp_mqtt_client_enqueue(mqttClient,topic.c_str(),value.c_str(),value.length(),1,1,true)>=0;}
String mqttTopic(const char* type,const char* key){return mqttBase+"/"+type+"/"+key;}
String mqttDevice(){String s="{\"identifiers\":[";s+=quoteJSON(mqttID);s+="],\"name\":";s+=quoteJSON(deviceName.length()?deviceName:apName);
  s+=",\"manufacturer\":\"PixelMagic\",\"model\":\"S3 Universal Matrix\",\"sw_version\":\"0.9.5\",\"configuration_url\":";s+=quoteJSON(String("http://")+WiFi.localIP().toString()+"/");s+='}';return s;}
bool mqttEntity(const char* domain,const char* key,const char* name,const String &extra){
  String s="{\"name\":";s+=quoteJSON(name);s+=",\"unique_id\":";s+=quoteJSON(mqttID+"_"+key);s+=",\"device\":";s+=mqttDevice();s+=",\"availability_topic\":";s+=quoteJSON(mqttAvailability);s+=extra;s+='}';
  return mqttSend(String("homeassistant/")+domain+"/"+mqttID+"/"+key+"/config",s);
}
String mqttField(const char* field,const String &value){String s=",\"";s+=field;s+="\":";s+=quoteJSON(value);return s;}
String mqttStateField(const char* key){return mqttField("state_topic",mqttTopic("state",key));}
String mqttCommandField(const char* key){return mqttField("command_topic",mqttTopic("set",key));}
// Shared diagnostics JSON topic; numeric null maps to unknown in HA.
bool mqttDiagSensor(const char* key,const char* name,const char* field,const char* extra=""){
  String s=mqttField("state_topic",mqttTopic("state","diagnostics"));
  s+=mqttField("value_template",String("{{ value_json.diag.")+field+" }}");s+=",\"entity_category\":\"diagnostic\"";s+=extra;
  return mqttEntity("sensor",key,name,s);
}
bool mqttDiscovery(){
  String l=mqttStateField("power")+mqttCommandField("power");l+=mqttField("brightness_state_topic",mqttTopic("state","brightness"));l+=mqttField("brightness_command_topic",mqttTopic("set","brightness"));l+=mqttField("effect_state_topic",mqttTopic("state","effect"));l+=mqttField("effect_command_topic",mqttTopic("set","effect"));l+=",\"brightness_scale\":10,\"effect_list\":[";l+=quoteJSON(HA_AUTO);for(auto n:haEffects){l+=',';l+=quoteJSON(n);}for(uint8_t i=SCENES;i<TOTAL_SCENES;i++)if(sceneAvailable(i)){l+=',';l+=quoteJSON(sceneName(i));}for(Mode m:{CLOCK,SCROLL,COUNTDOWN}){l+=',';l+=quoteJSON(extraModeName(m));}l+=']';
  bool ok=mqttEntity("light","light","Светильник",l);
  ok=mqttEntity("switch","schedule","Расписание",mqttStateField("schedule")+mqttCommandField("schedule"))&&ok;
  ok=mqttEntity("switch","shuffle","Случайный порядок",mqttStateField("shuffle")+mqttCommandField("shuffle"))&&ok;
  ok=mqttEntity("number","duration","Длительность сцены",mqttStateField("duration")+mqttCommandField("duration")+",\"min\":5,\"max\":120,\"step\":1,\"unit_of_measurement\":\"s\",\"mode\":\"box\"")&&ok;
  ok=mqttEntity("number","speed","Скорость анимации",mqttStateField("speed")+mqttCommandField("speed")+",\"min\":50,\"max\":200,\"step\":1,\"unit_of_measurement\":\"%\",\"mode\":\"box\"")&&ok;
  ok=mqttEntity("button","next","Следующая сцена",mqttCommandField("next"))&&ok;
  ok=mqttEntity("button","prev","Предыдущая сцена",mqttCommandField("prev"))&&ok;
  ok=mqttEntity("sensor","scene","Текущая сцена",mqttStateField("scene"))&&ok;
  ok=mqttEntity("sensor","rssi","Wi-Fi RSSI",mqttStateField("rssi")+",\"device_class\":\"signal_strength\",\"unit_of_measurement\":\"dBm\",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("sensor","uptime","Время работы",mqttStateField("uptime")+",\"device_class\":\"duration\",\"unit_of_measurement\":\"s\",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("sensor","ip","IP-адрес",mqttStateField("ip")+",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("sensor","version","Версия прошивки",mqttStateField("version")+",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("binary_sensor","clock","Время синхронизировано",mqttStateField("clock")+",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttDiagSensor("cpu","Загрузка CPU","cpu",",\"unit_of_measurement\":\"%\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("cpu0","Загрузка CPU0","cpu0",",\"unit_of_measurement\":\"%\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("cpu1","Загрузка CPU1","cpu1",",\"unit_of_measurement\":\"%\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("chip_temp","Температура кристалла","temp",",\"unit_of_measurement\":\"°C\",\"state_class\":\"measurement\",\"device_class\":\"temperature\"")&&ok;
  ok=mqttDiagSensor("heap_free","Свободная RAM","heapFree",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("heap_used","Занято RAM (heap)","heapUsed",",\"unit_of_measurement\":\"%\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("heap_min","Минимум свободной RAM","heapMin",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("heap_largest","Макс. свободный блок RAM","heapLargest",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("psram_free","Свободная PSRAM","psramFree",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("psram_used","Занято PSRAM","psramUsed",",\"unit_of_measurement\":\"%\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("flash_size","Объём Flash","flash",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("sketch_size","Размер прошивки","sketch",",\"unit_of_measurement\":\"B\",\"state_class\":\"measurement\",\"device_class\":\"data_size\"")&&ok;
  ok=mqttDiagSensor("fps","Частота кадров","fps",",\"unit_of_measurement\":\"fps\",\"state_class\":\"measurement\"")&&ok;
  ok=mqttDiagSensor("cpu_mhz","Частота CPU","mhz",",\"unit_of_measurement\":\"MHz\",\"state_class\":\"measurement\",\"device_class\":\"frequency\"")&&ok;
  ok=mqttDiagSensor("reset_reason","Причина перезапуска","reset","")&&ok;
  ok=mqttEntity("switch","status_led","Диагностический RGB",mqttStateField("status_led")+mqttCommandField("status_led")+",\"entity_category\":\"config\"")&&ok;
  ok=mqttEntity("number","rgb_brightness","Яркость RGB",mqttStateField("rgb_brightness")+mqttCommandField("rgb_brightness")+",\"min\":1,\"max\":20,\"step\":1,\"unit_of_measurement\":\"%\",\"entity_category\":\"config\"")&&ok;
  ok=mqttEntity("switch","rgb_night","Ночной режим RGB",mqttStateField("rgb_night")+mqttCommandField("rgb_night")+",\"entity_category\":\"config\"")&&ok;
  ok=mqttEntity("binary_sensor","protection","Аварийная блокировка",mqttField("state_topic",mqttTopic("state","diagnostics"))+mqttField("value_template","{{ value_json.diag.protection }}")+",\"device_class\":\"problem\",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("binary_sensor","watchdog","Watchdog активен",mqttField("state_topic",mqttTopic("state","diagnostics"))+mqttField("value_template","{{ value_json.diag.watchdog }}")+",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttDiagSensor("thermal_cap","Тепловой лимит яркости","healthCap",",\"unit_of_measurement\":\"%\"")&&ok;
  ok=mqttEntity("sensor","matrix_resolution","Разрешение матрицы",mqttStateField("matrix_resolution")+",\"entity_category\":\"diagnostic\"")&&ok;
  ok=mqttEntity("sensor","matrix_leds","Количество светодиодов",mqttStateField("matrix_leds")+",\"entity_category\":\"diagnostic\"")&&ok;
  return ok;
}
bool mqttStateValue(unsigned i,const char* key,const String &v,bool force){if(!force&&mqttCache[i]==v)return true;if(!mqttSend(mqttTopic("state",key),v))return false;mqttCache[i]=v;return true;}
bool mqttPublishState(bool force,bool telemetry){
  if(mode==AUTO)mqttEffect=HA_AUTO;else if(mode==SINGLE)mqttEffect=(scene<SCENES?haEffects[scene]:sceneName(scene));
  if(mode>=CLOCK)mqttEffect=mode==SPECIAL?HA_AUTO:extraModeName(mode);
  if(mode==OFF){bool found=false;for(uint8_t i=SCENES;i<TOTAL_SCENES;i++)if(mqttEffect==sceneName(i)&&!sceneAvailable(i))found=true;if(found)mqttEffect=HA_AUTO;}
  bool ok=mqttStateValue(0,"power",mode==OFF?"OFF":"ON",force);
  ok=mqttStateValue(1,"brightness",String(brightnessPct),force)&&ok;
  ok=mqttStateValue(2,"effect",mqttEffect,force)&&ok;
  ok=mqttStateValue(3,"schedule",schedule.enabled?"ON":"OFF",force)&&ok;
  ok=mqttStateValue(4,"shuffle",shuffle?"ON":"OFF",force)&&ok;
  ok=mqttStateValue(5,"duration",String(durationSec),force)&&ok;
  ok=mqttStateValue(6,"speed",String(speedPct),force)&&ok;
  ok=mqttStateValue(7,"scene",mode==OFF?"Выключено":mode>=CLOCK?extraModeName(mode):mode>2?HA_DIAG:(scene<SCENES?haEffects[scene]:sceneName(scene)),force)&&ok;
  ok=mqttStateValue(8,"clock",clockValid()?"ON":"OFF",force)&&ok;
  ok=mqttStateValue(13,"status_led",statusEnabled?"ON":"OFF",force)&&ok;
  ok=mqttStateValue(14,"rgb_brightness",String(statusBrightness),force)&&ok;
  ok=mqttStateValue(15,"rgb_night",statusNight?"ON":"OFF",force)&&ok;
  if(telemetry||force){ok=mqttStateValue(9,"rssi",String(WiFi.RSSI()),force)&&ok;ok=mqttStateValue(10,"uptime",String(diagUptime()),force)&&ok;ok=mqttStateValue(11,"ip",WiFi.localIP().toString(),force)&&ok;ok=mqttStateValue(12,"version","0.9.5",force)&&ok;}
  if(telemetry||force){String d="{";appendDiagnostics(d);d.remove(1,1);d+="}";ok=mqttSend(mqttTopic("state","diagnostics"),d)&&ok;}
  if(telemetry||force){ok=mqttStateValue(16,"matrix_resolution",String(unsigned(matrix93.w))+"x"+String(unsigned(matrix93.h)),force)&&ok;ok=mqttStateValue(17,"matrix_leds",String(physicalCount),force)&&ok;}
  return ok;
}
bool mqttNumber(const char* value,unsigned lo,unsigned hi,unsigned &n){ // HA number may use 20.0, accept only exact integers
  n=0;if(!*value)return false;const char* p=value;while(*p>='0'&&*p<='9'){n=n*10+(*p++-'0');if(n>hi)return false;}if(p==value)return false;if(*p=='.'){++p;if(*p!='0')return false;while(*p=='0')++p;}return !*p&&n>=lo&&n<=hi;
}
bool mqttApply(const MqttCommand &c){
  const char* k=c.key,*v=c.value;unsigned n;
  if(!strcmp(k,"status_led")){if(strcmp(v,"ON")&&strcmp(v,"OFF"))return false;setStatusLED(!strcmp(v,"ON"));return true;}
  if(!strcmp(k,"rgb_brightness")){if(!mqttNumber(v,1,20,n))return false;setStatusOptions(n,statusNight);return true;}
  if(!strcmp(k,"rgb_night")){if(strcmp(v,"ON")&&strcmp(v,"OFF"))return false;setStatusOptions(statusBrightness,!strcmp(v,"ON"));return true;}
  if(!strcmp(k,"power")){if(!strcmp(v,"OFF")){if(mode!=OFF)manualSelect(OFF,scene);return true;}if(!strcmp(v,"ON")){if(mode==OFF)manualSelect(AUTO,scene);return true;}return false;}
  if(!strcmp(k,"effect")){for(Mode m:{CLOCK,SCROLL,COUNTDOWN})if(!strcmp(v,extraModeName(m))){manualSelect(m,scene);return true;}if(!strcmp(v,HA_AUTO)){manualSelect(AUTO,scene);return true;}for(uint8_t i=0;i<SCENES;i++)if(!strcmp(v,haEffects[i])){manualSelect(SINGLE,i);return true;}const char* legacyNames[]={"Пряничный человечек","Пингвин","Варежка","Часовня"};const uint8_t legacySlots[]={13,15,17,20};for(uint8_t i=0;i<4;i++)if(!strcmp(v,legacyNames[i])){manualSelect(SINGLE,legacySlots[i]);return true;}for(uint8_t i=SCENES;i<TOTAL_SCENES;i++)if(sceneAvailable(i)&&!strcmp(v,sceneName(i))){manualSelect(SINGLE,i);return true;}return false;}
  if(!strcmp(k,"brightness")){if(!mqttNumber(v,0,brightnessCap,n))return false;if(!n){if(mode!=OFF)manualSelect(OFF,scene);return true;}if(brightnessPct!=n){brightnessPct=n;saveSettings();}return true;}
  if(!strcmp(k,"duration")){if(!mqttNumber(v,5,120,n))return false;if(durationSec!=n){durationSec=n;saveSettings();}return true;}
  if(!strcmp(k,"speed")){if(!mqttNumber(v,50,200,n))return false;if(speedPct!=n){speedPct=n;saveSettings();}return true;}
  if(!strcmp(k,"schedule")||!strcmp(k,"shuffle")){if(strcmp(v,"ON")&&strcmp(v,"OFF"))return false;bool on=!strcmp(v,"ON");if(!strcmp(k,"schedule")){if(schedule.enabled!=on){schedule.enabled=on;saveSchedule();resetSchedule();}}else if(shuffle!=on){shuffle=on;saveSettings();}return true;}
  if(!strcmp(v,"PRESS")&&(!strcmp(k,"next")||!strcmp(k,"prev"))){manualNext(!strcmp(k,"next")?1:-1);return true;}return false;
}
void mqttStop(){
  if(mqttClient){ // Only on explicit config changes; send old broker offline best-effort before stop.
    if(mqttConnected.load())esp_mqtt_client_publish(mqttClient,mqttAvailability.c_str(),"offline",7,1,1);
    esp_mqtt_client_stop(mqttClient);esp_mqtt_client_destroy(mqttClient);mqttClient=nullptr;
  }
  mqttConnected.store(false);mqttAnnounce.store(false);++mqttGeneration;if(mqttQueue)xQueueReset(mqttQueue);
}
void mqttStart(){
  mqttLastStart=millis();if(!mqttQueue)return;esp_mqtt_client_config_t cfg{};cfg.host=mqttSettings.host.c_str();cfg.port=mqttSettings.port;cfg.transport=MQTT_TRANSPORT_OVER_TCP;cfg.client_id=mqttID.c_str();cfg.username=mqttSettings.user.length()?mqttSettings.user.c_str():nullptr;cfg.password=mqttSettings.password.length()?mqttSettings.password.c_str():nullptr;cfg.lwt_topic=mqttAvailability.c_str();cfg.lwt_msg="offline";cfg.lwt_msg_len=7;cfg.lwt_qos=1;cfg.lwt_retain=1;cfg.keepalive=30;cfg.network_timeout_ms=2000;cfg.reconnect_timeout_ms=10000;cfg.buffer_size=2048;cfg.task_stack=6144;
  mqttClient=esp_mqtt_client_init(&cfg);if(!mqttClient)return;if(esp_mqtt_client_register_event(mqttClient,MQTT_EVENT_ANY,mqttEvent,nullptr)!=ESP_OK||esp_mqtt_client_start(mqttClient)!=ESP_OK){esp_mqtt_client_destroy(mqttClient);mqttClient=nullptr;}
}
void mqttTick(){
  if(mqttRestart){mqttRestart=false;mqttStop();mqttLastStart=mqttLastAnnounce=0;}
  if(!mqttSettings.enabled||!mqttQueue)return;
  uint32_t now=millis();if(!mqttClient){if(WiFi.status()==WL_CONNECTED&&(!mqttLastStart||now-mqttLastStart>=10000))mqttStart();return;}
  if(!mqttConnected.load()||WiFi.status()!=WL_CONNECTED)return;
  MqttCommand c;for(int i=0;i<8&&xQueueReceive(mqttQueue,&c,0)==pdTRUE;i++){if(c.generation==mqttGeneration.load()&&mqttConnected.load()){if(!mqttApply(c))Serial.println("MQTT rejected invalid command");mqttForceState=true;}}
  bool announce=mqttAnnounce.load()&&(!mqttLastAnnounce||now-mqttLastAnnounce>=2000)&&mqttAnnounce.exchange(false);
  if(announce){mqttLastAnnounce=now;if(!mqttDiscovery()||!mqttPublishState(true,true)||!mqttSend(mqttAvailability,"online"))mqttAnnounce.store(true);mqttLastState=mqttLastFull=now;return;}
  if(now-mqttLastState>=250){mqttLastState=now;bool telemetry=now-mqttLastFull>=30000;bool force=mqttForceState;mqttForceState=false;if(!mqttPublishState(force,telemetry))mqttForceState=true;else if(telemetry)mqttLastFull=now;}
}
