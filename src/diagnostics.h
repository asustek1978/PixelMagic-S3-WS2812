#pragma once
#include <esp_freertos_hooks.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <esp_attr.h>
#include <esp_system.h>
// Sample the task interrupted by each 1 kHz scheduler tick. This is an
// estimate of CPU busy time, not FreeRTOS runtime accounting. No SDK rebuild.
// One writer per core. All counters are lock-free 32-bit atomics in DRAM.
static_assert(ATOMIC_INT_LOCK_FREE==2,"ISR counters must be lock-free");
static std::atomic<uint32_t> diagSamples[2]{{0},{0}},diagIdle[2]{{0},{0}};
static TaskHandle_t diagIdleTask[2]={nullptr,nullptr};
static bool diagHookOK[2]={false,false};
static uint32_t diagPrevN[2]={},diagPrevI[2]={};
static float diagCPU[2]={NAN,NAN},diagCPUAvg=NAN,diagTemp=NAN,diagFPS=0;
static uint32_t diagHeap=0,diagHeapTotal=0,diagHeapMin=0,diagLargest=0,diagPS=0,diagPSTotal=0,diagFlash=0,diagSketch=0,diagLast=0,diagPrevFrames=0;
static uint32_t diagCPUClock=0;
static void IRAM_ATTR diagSample(unsigned core){
  // Avoid running code outside IRAM from the tick interrupt.
  bool idle=xTaskGetCurrentTaskHandleForCPU(core)==diagIdleTask[core];
  if(idle)diagIdle[core].store(diagIdle[core].load(std::memory_order_relaxed)+1,std::memory_order_relaxed);
  diagSamples[core].store(diagSamples[core].load(std::memory_order_relaxed)+1,std::memory_order_relaxed);
}
static void IRAM_ATTR diagHook0(){diagSample(0);}
static void IRAM_ATTR diagHook1(){diagSample(1);}
static float diagLoad(uint32_t n,uint32_t idle){return n?100.0f*(n-(idle>n?n:idle))/n:NAN;}
static float diagUsed(uint32_t total,uint32_t free){return total?100.0f*(total-(free>total?total:free))/total:NAN;}
static void diagMemory(){
  diagHeap=ESP.getFreeHeap();diagHeapTotal=ESP.getHeapSize();diagHeapMin=ESP.getMinFreeHeap();
  diagLargest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  diagPS=ESP.getFreePsram();diagPSTotal=ESP.getPsramSize();diagFlash=ESP.getFlashChipSize();diagSketch=ESP.getSketchSize();diagCPUClock=ESP.getCpuFreqMHz();
  const float v=temperatureRead();diagTemp=isfinite(v)&&v>=-40&&v<=125?v:NAN;
}
static void diagBegin(){
  for(unsigned i=0;i<2;i++)diagIdleTask[i]=xTaskGetIdleTaskHandleForCPU(i);
  diagHookOK[0]=diagIdleTask[0]&&esp_register_freertos_tick_hook_for_cpu(diagHook0,0)==ESP_OK;
  diagHookOK[1]=diagIdleTask[1]&&esp_register_freertos_tick_hook_for_cpu(diagHook1,1)==ESP_OK;
  diagLast=millis();diagPrevFrames=diagFrames;diagMemory();
  Serial.printf("Diagnostics: CPU hooks %u/%u, RGB GPIO48\n",unsigned(diagHookOK[0]),unsigned(diagHookOK[1]));
}
static void diagTick(){
  uint32_t now=millis(),dt=now-diagLast;if(dt<5000)return;
  diagLast=now;
  for(unsigned i=0;i<2;i++){
    // Read idle before total; tiny cross-tick skew is bounded and clamped.
    uint32_t a=diagIdle[i].load(std::memory_order_relaxed),n=diagSamples[i].load(std::memory_order_relaxed);
    uint32_t dn=n-diagPrevN[i],da=a-diagPrevI[i];
    // Tick count must be plausible for this sampling interval; otherwise unavailable.
    diagCPU[i]=diagHookOK[i]&&dn>=dt/2&&uint64_t(dn)<=uint64_t(dt)*2?diagLoad(dn,da):NAN;
    diagPrevN[i]=n;diagPrevI[i]=a;
  }
  diagCPUAvg=isfinite(diagCPU[0])&&isfinite(diagCPU[1])?(diagCPU[0]+diagCPU[1])*0.5f:NAN;
  diagFPS=mode==OFF?0:1000.0f*uint32_t(diagFrames-diagPrevFrames)/dt;diagPrevFrames=diagFrames;
  diagMemory();
}
static String diagNumber(float v){if(!isfinite(v))return String("null");char b[24];snprintf(b,sizeof(b),"%.1f",double(v));return String(b);}
static const char* diagReset(){switch(esp_reset_reason()){
  case ESP_RST_POWERON:return "POWERON";case ESP_RST_EXT:return "EXTERNAL";case ESP_RST_SW:return "SOFTWARE";case ESP_RST_PANIC:return "PANIC";case ESP_RST_INT_WDT:return "INT_WDT";case ESP_RST_TASK_WDT:return "TASK_WDT";case ESP_RST_WDT:return "WDT";case ESP_RST_DEEPSLEEP:return "DEEPSLEEP";case ESP_RST_BROWNOUT:return "BROWNOUT";case ESP_RST_SDIO:return "SDIO";default:return "UNKNOWN";}}
static uint32_t diagUptime(){return uint32_t(esp_timer_get_time()/1000000ULL);}
static void appendDiagnostics(String &s){
  s+=",\"diag\":{\"cpu\":";s+=diagNumber(diagCPUAvg);s+=",\"cpu0\":";s+=diagNumber(diagCPU[0]);s+=",\"cpu1\":";s+=diagNumber(diagCPU[1]);s+=",\"temp\":";s+=diagNumber(diagTemp);
  s+=",\"heapFree\":";s+=diagHeap;s+=",\"heapTotal\":";s+=diagHeapTotal;s+=",\"heapMin\":";s+=diagHeapMin;s+=",\"heapLargest\":";s+=diagLargest;s+=",\"heapUsed\":";s+=diagNumber(diagUsed(diagHeapTotal,diagHeap));
  s+=",\"psramFree\":";s+=diagPS;s+=",\"psramTotal\":";s+=diagPSTotal;s+=",\"psramUsed\":";s+=diagNumber(diagUsed(diagPSTotal,diagPS));s+=",\"flash\":";s+=diagFlash;s+=",\"sketch\":";s+=diagSketch;s+=",\"mhz\":";s+=diagCPUClock;s+=",\"fps\":";s+=diagNumber(diagFPS);
  s+=",\"uptime\":";s+=diagUptime();s+=",\"rssi\":";if(WiFi.status()==WL_CONNECTED)s+=String(WiFi.RSSI());else s+="null";s+=",\"reset\":";s+=quoteJSON(diagReset());s+=",\"protection\":";s+=quoteJSON(outputLocked()?"ON":"OFF");s+=",\"watchdog\":";s+=quoteJSON(wdtReady?"ON":"OFF");s+=",\"healthCap\":";s+=unsigned(healthCap);s+='}';
}
