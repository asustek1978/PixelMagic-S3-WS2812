#pragma once
#include <Update.h>
#include <esp_ota_ops.h>
// WebServer 2.0.17 processes a multipart request synchronously in handleClient().
// Only the final authenticated handler can commit a fully received app image.
struct OtaState {bool seen=false,active=false,complete=false,failed=false;uint32_t expected=0,received=0;const char* error="No file";};
OtaState ota;
bool rebootPending=false;uint32_t rebootAt=0;
void otaFail(const char* reason){if(Update.isRunning())Update.abort();logEvent(reason);ota.active=false;ota.complete=false;ota.failed=true;ota.error=reason;Serial.printf("OTA failed: %s\n",reason);}
bool otaSize(uint32_t &out){String s=server.header("X-PixelMagic-Size");if(!s.length()||s.length()>8)return false;uint32_t n=0;for(unsigned i=0;i<s.length();i++){if(s[i]<'0'||s[i]>'9')return false;n=n*10+s[i]-'0';}const esp_partition_t* p=esp_ota_get_next_update_partition(nullptr);if(!p||n<1024||n>p->size)return false;out=n;return true;}
void otaUpload(){
  if(!server.authenticate("admin",accessKey.c_str())||server.header("X-PixelMagic")!="1")return;
  feedWatchdog();HTTPUpload &u=server.upload();
  switch(u.status){
    case UPLOAD_FILE_START: {
      if(ota.seen){otaFail("Only one file allowed");return;}ota.seen=true;
      if(u.name!="firmware"||u.filename!="firmware.bin"||!otaSize(ota.expected)){otaFail("Expected firmware.bin, valid size and OTA partition");return;}
      if(!Update.begin(ota.expected,U_FLASH)){otaFail("Cannot start OTA");return;}
      String digest=server.header("X-PixelMagic-MD5");if(digest.length()){bool ok=digest.length()==32;for(unsigned i=0;i<digest.length();i++)if(hexDigit(digest[i])<0)ok=false;if(!ok||!Update.setMD5(digest.c_str())){otaFail("Invalid MD5");return;}}
      ota.active=true;logEvent("OTA started");manualSelect(OFF,scene);statusTick();Serial.printf("OTA start: %lu bytes\n",(unsigned long)ota.expected);break;}
    case UPLOAD_FILE_WRITE:
      if(!ota.active||ota.failed)return;if(!u.currentSize)return;
      if(u.currentSize>ota.expected-ota.received){otaFail("Size mismatch");return;}
      // ESP image header: magic 0xE9, chip id 9 for ESP32-S3 (little endian).
      if(!ota.received&&(u.currentSize<36||u.buf[0]!=0xe9||u.buf[12]!=9||u.buf[13]!=0||u.buf[32]!=0x32||u.buf[33]!=0x54||u.buf[34]!=0xcd||u.buf[35]!=0xab)){otaFail("Not an ESP32-S3 app image");return;}
      if(Update.write(u.buf,u.currentSize)!=u.currentSize){otaFail("Flash write failed");return;}ota.received+=u.currentSize;break;
    case UPLOAD_FILE_END:
      if(ota.active&&!ota.failed){if(ota.received!=ota.expected||u.totalSize!=ota.expected)otaFail("Incomplete firmware");else ota.complete=true;}break;
    case UPLOAD_FILE_ABORTED:otaFail("Upload interrupted");break;
  }
}
void otaFinish(){
  if(!auth(true)){if(ota.active)otaFail("Unauthorized");return;}
  if(!ota.active||!ota.complete||ota.failed){if(ota.active)otaFail("Incomplete upload");server.send(400,"text/plain",ota.error);return;}
  // false: Update must have received exactly the declared size; ESP-IDF verifies image on activation.
  if(!Update.end(false)){otaFail("Firmware validation or activation failed");server.send(400,"text/plain",ota.error);return;}
  ota.active=false;logEvent("OTA installed");rebootPending=true;rebootAt=millis();statusTick();server.send(200,"text/plain","OK: firmware installed; rebooting");Serial.println("OTA completed; restarting");
}
void afterHttp(){if(ota.active)otaFail("Request ended without commit");ota=OtaState{};}
