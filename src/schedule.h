#pragma once
#include <time.h>
#include <sys/time.h>
#include <atomic>
#include <esp_sntp.h>

// ESP-IDF 4.4 uses 32-bit time_t. Keep a safe margin below 2038.
constexpr uint32_t MIN_EPOCH=1704067200UL, MAX_EPOCH=2145916800UL; // 2024-01-01 .. 2038-01-01 exclusive
const char* const TZ_RULES[]={"MSK-3","CET-1CEST,M3.5.0/2,M10.5.0/3","UTC0","EET-2EEST,M3.5.0/3,M10.5.0/4","YEKT-5","NOVT-7","VLAT-10"};
constexpr uint8_t TZ_COUNT=sizeof(TZ_RULES)/sizeof(TZ_RULES[0]);
struct Schedule {bool enabled=true;uint8_t days=127,zone=0;uint16_t on=540,off=1260;};
Schedule schedule;
struct Event {time_t at;bool on;Event(time_t a=0,bool v=false):at(a),on(v){}};
struct Events {Event previous,next;};
// A selected weekday is the day of START; overnight end is on the following day.
Events eventsAt(time_t now,const Schedule &s){
  Events e;struct tm local{};localtime_r(&now,&local);
  for(int d=-8;d<=8;d++){
    struct tm day=local;day.tm_mday+=d;day.tm_hour=12;day.tm_min=day.tm_sec=0;day.tm_isdst=-1;
    if(mktime(&day)==(time_t)-1)continue;
    if(!(s.days&(1U<<((day.tm_wday+6)%7))))continue;
    for(int k=0;k<2;k++){
      struct tm t=day;const unsigned minute=k?s.off:s.on;
      if(k&&s.off<s.on)t.tm_mday++;
      t.tm_hour=minute/60;t.tm_min=minute%60;t.tm_sec=0;t.tm_isdst=-1;
      const time_t at=mktime(&t);if(at==(time_t)-1)continue;
      if(at<=now&&(!e.previous.at||at>e.previous.at))e.previous={at,k==0};
      if(at>now&&(!e.next.at||at<e.next.at))e.next={at,k==0};
    }
  }return e;
}
std::atomic<uint32_t> ntpReceived{0};
uint32_t lastSync=0;uint8_t clockSource=0; // 0=not synchronized, 1=NTP, 2=phone
bool manualOverride=false,haveEvent=false;time_t appliedEvent=0;bool appliedOn=false;
Events scheduleEvents;
uint32_t lastScheduleTick=0;
bool validEpoch(time_t t){return t>=MIN_EPOCH&&t<MAX_EPOCH;}
bool clockValid(){return clockSource&&validEpoch(time(nullptr));}
void onNtp(struct timeval *tv){if(validEpoch(tv->tv_sec))ntpReceived.store(uint32_t(tv->tv_sec));}
void setZone(){setenv("TZ",TZ_RULES[schedule.zone],1);tzset();}
void loadSchedule(){
  if(prefsOK){schedule.enabled=prefs.getBool("schedOn",true);schedule.days=prefs.getUChar("schedDays",127);schedule.zone=prefs.getUChar("schedTZ",0);schedule.on=prefs.getUShort("schedStart",540);schedule.off=prefs.getUShort("schedStop",1260);}
  if(!schedule.days||schedule.days>127)schedule.days=127;if(schedule.zone>=TZ_COUNT)schedule.zone=0;
  if(schedule.on>1439||schedule.off>1439||schedule.on==schedule.off){schedule.on=540;schedule.off=1260;}
  setZone();
}
void saveSchedule(){if(prefsOK){prefs.putBool("schedOn",schedule.enabled);prefs.putUChar("schedDays",schedule.days);prefs.putUChar("schedTZ",schedule.zone);prefs.putUShort("schedStart",schedule.on);prefs.putUShort("schedStop",schedule.off);}}
void startNtp(){sntp_set_time_sync_notification_cb(onNtp);sntp_set_sync_interval(3600000UL);configTzTime(TZ_RULES[schedule.zone],"pool.ntp.org","time.cloudflare.com","time.google.com");}
void scheduleTick(bool force=false){
  uint32_t sync=ntpReceived.exchange(0);if(sync){clockSource=1;lastSync=sync;force=true;Serial.println("Clock synchronized: NTP");}
  uint32_t nowMs=millis();if(!force&&nowMs-lastScheduleTick<1000)return;lastScheduleTick=nowMs;
  if(!schedule.enabled||!clockValid()){scheduleEvents={};haveEvent=false;return;}
  scheduleEvents=eventsAt(time(nullptr),schedule);const Event e=scheduleEvents.previous;
  if(!e.at)return;
  if(!haveEvent||e.at!=appliedEvent||e.on!=appliedOn){
    // First valid sync or a new boundary: cancel override and reconcile even after a time jump.
    haveEvent=true;appliedEvent=e.at;appliedOn=e.on;manualOverride=false;
    select(e.on?AUTO:OFF,e.on?firstScene():scene);
    Serial.printf("Schedule: %s\n",e.on?"ON":"OFF");
  }
}
void manualSelect(Mode m,uint8_t s=0){scheduleTick(true);cancelHoliday();manualOverride=schedule.enabled;select(m,s);}
void manualNext(int dir){scheduleTick(true);cancelHoliday();manualOverride=schedule.enabled;nextScene(dir);}
void resetSchedule(){haveEvent=false;manualOverride=false;if(schedule.enabled&&!clockValid())select(OFF,scene);scheduleTick(true);}
void appendTimeState(String &s){
  bool valid=clockValid();time_t now=time(nullptr);char formatted[32]="";if(valid){struct tm t{};localtime_r(&now,&t);strftime(formatted,sizeof(formatted),"%d.%m.%Y %H:%M:%S",&t);}
  s+=",\"clockValid\":";s+=(valid?"true":"false");s+=",\"clock\":";s+=quoteJSON(String(formatted));s+=",\"clockSource\":";s+=unsigned(clockSource);
  s+=",\"lastSync\":";s+=lastSync;formatted[0]=0;if(lastSync){time_t ts=lastSync;struct tm t{};localtime_r(&ts,&t);strftime(formatted,sizeof(formatted),"%d.%m.%Y %H:%M:%S",&t);}s+=",\"lastSyncLocal\":";s+=quoteJSON(String(formatted));s+=",\"scheduleEnabled\":";s+=(schedule.enabled?"true":"false");s+=",\"scheduleDays\":";s+=unsigned(schedule.days);s+=",\"zone\":";s+=unsigned(schedule.zone);s+=",\"onMinute\":";s+=unsigned(schedule.on);s+=",\"offMinute\":";s+=unsigned(schedule.off);s+=",\"manualOverride\":";s+=(manualOverride?"true":"false");
  s+=",\"nextEpoch\":";s+=uint32_t(scheduleEvents.next.at);s+=",\"nextOn\":";s+=(scheduleEvents.next.on?"true":"false");s+=",\"nextIn\":";s+=uint32_t(valid&&scheduleEvents.next.at>now?scheduleEvents.next.at-now:0);s+=",\"nextLocal\":";
  formatted[0]=0;if(valid&&scheduleEvents.next.at){struct tm t{};localtime_r(&scheduleEvents.next.at,&t);strftime(formatted,sizeof(formatted),"%d.%m %H:%M",&t);}s+=quoteJSON(String(formatted));
}
