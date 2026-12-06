#pragma once
#include <LittleFS.h>
#include <stdlib.h>
#include <string.h>
constexpr uint8_t PICTURE_COUNT=8, ANIMATION_COUNT=4, ANIMATION_FIRST=SCENES+PICTURE_COUNT, TOTAL_SCENES=ANIMATION_FIRST+ANIMATION_COUNT;
constexpr size_t PICTURE_BYTES=32*32*3;
static uint8_t *picturePixels=nullptr;
static uint8_t pictureW[PICTURE_COUNT]={},pictureH[PICTURE_COUNT]={};
static size_t imageBytes(unsigned w,unsigned h){return size_t(w)*h*3;}
static uint8_t picturePresent=0,picturePlaylist=0;
static bool pictureFS=false;
static const char* const pictureNames[]={"Моя картинка 1","Моя картинка 2","Моя картинка 3","Моя картинка 4","Моя картинка 5","Моя картинка 6","Моя картинка 7","Моя картинка 8"};
static String picturePath(uint8_t slot){return String("/pmimg")+String(unsigned(slot))+".rgb";}
static uint8_t *pictureData(uint8_t slot){return picturePixels+size_t(slot)*MAX_RGB_BYTES;}
static bool sceneAvailable(uint8_t i);
static bool sceneEnabled(uint8_t i);
static const char* sceneName(uint8_t i);
static void savePicturePlaylist(){if(prefsOK)prefs.putUChar("picList",picturePlaylist);}
static bool readPictureFile(const String &path,uint8_t *data,uint8_t &w,uint8_t &h){if(!LittleFS.exists(path))return false;File f=LittleFS.open(path,"r");if(!f)return false;w=h=32;if(f.size()!=PICTURE_BYTES){uint8_t header[6];if(f.read(header,6)!=6||memcmp(header,"PMG2",4)||!validSide(header[4])||!validSide(header[5]))return false;w=header[4];h=header[5];if(f.size()!=6+imageBytes(w,h))return false;}return f.read(data,imageBytes(w,h))==imageBytes(w,h);}

static void scanPictures(){
  picturePresent=0;if(!pictureFS||!picturePixels){picturePlaylist=0;return;}
  for(uint8_t i=0;i<PICTURE_COUNT;i++){
    String path=picturePath(i),bak=path+".bak",tmp=path+".tmp";
    if(readPictureFile(path,pictureData(i),pictureW[i],pictureH[i])){picturePresent|=1U<<i;LittleFS.remove(bak);}
    else if(readPictureFile(bak,pictureData(i),pictureW[i],pictureH[i])){picturePresent|=1U<<i;LittleFS.remove(path);LittleFS.rename(bak,path);}
    LittleFS.remove(tmp);
  }
  picturePlaylist&=picturePresent;
}
static void picturesBegin(){
  picturePixels=static_cast<uint8_t*>(ps_malloc(MAX_RGB_BYTES*PICTURE_COUNT));
  if(!picturePixels)picturePixels=static_cast<uint8_t*>(malloc(MAX_RGB_BYTES*PICTURE_COUNT));
  if(!picturePixels){Serial.println("Picture buffer allocation failed");return;}
  picturePlaylist=prefsOK?prefs.getUChar("picList",0):0;
  pictureFS=LittleFS.begin(false);scanPictures();
}
static bool initPictures(){if(pictureFS)return true;if(!picturePixels)return false;pictureFS=LittleFS.begin(true);if(pictureFS)scanPictures();return pictureFS;}
static int hexDigit(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static bool decodePicture(const String &hex,uint8_t *buf,size_t len=PICTURE_BYTES){if(len>MAX_RGB_BYTES||hex.length()!=len*2)return false;for(size_t i=0;i<len;i++){int a=hexDigit(hex[i*2]),b=hexDigit(hex[i*2+1]);if(a<0||b<0)return false;buf[i]=(a<<4)|b;}return true;}
static bool writePicture(uint8_t i,const uint8_t *data,uint8_t w=32,uint8_t h=32){
  if(!pictureFS||!picturePixels||i>=PICTURE_COUNT||!validSide(w)||!validSide(h))return false;
  String path=picturePath(i),tmp=path+".tmp",bak=path+".bak";
  // Recover an interrupted replacement before modifying this slot again.
  if(LittleFS.exists(bak)){if(!LittleFS.exists(path)){if(!LittleFS.rename(bak,path))return false;}else if(!LittleFS.remove(bak))return false;}
  File f=LittleFS.open(tmp,"w");if(!f)return false;size_t bytes=imageBytes(w,h);bool ok=true;if(w!=32||h!=32){uint8_t head[]={'P','M','G','2',w,h};ok=f.write(head,6)==6;}size_t n=ok?f.write(data,bytes):0;f.flush();f.close();
  if(n!=bytes){LittleFS.remove(tmp);return false;}
  bool old=LittleFS.exists(path);if(old&&!LittleFS.rename(path,bak)){LittleFS.remove(tmp);return false;}
  if(!LittleFS.rename(tmp,path)){if(old)LittleFS.rename(bak,path);LittleFS.remove(tmp);return false;}
  if(old)LittleFS.remove(bak);memcpy(pictureData(i),data,bytes);pictureW[i]=w;pictureH[i]=h;picturePresent|=1U<<i;return true;
}
static bool erasePicture(uint8_t i){if(!pictureFS||i>=PICTURE_COUNT)return false;String p=picturePath(i);if(LittleFS.exists(p+".bak")&&!LittleFS.remove(p+".bak"))return false;if(LittleFS.exists(p)&&!LittleFS.remove(p))return false;picturePresent&=~(1U<<i);picturePlaylist&=picturePresent;savePicturePlaylist();return true;}
static void drawPicture(uint8_t i){if(i>=PICTURE_COUNT||!picturePixels||!(picturePresent&(1U<<i)))return;nativeRGB=pictureData(i);nativeW=pictureW[i];nativeH=pictureH[i];if(nativeW==32&&nativeH==32){for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){size_t k=3*(y*32+x);px(x,y,CRGB(nativeRGB[k],nativeRGB[k+1],nativeRGB[k+2]));}}}
static void appendPictures(String &s){s+=",\"pictureFS\":";s+=(pictureFS?"true":"false");s+=",\"pictureMemory\":";s+=(picturePixels?"true":"false");s+=",\"picturePresent\":";s+=unsigned(picturePresent);s+=",\"picturePlaylist\":";s+=unsigned(picturePlaylist);}

static void appendPictureDims(String &s){s+=",\"pictureDims\":[";for(unsigned i=0;i<PICTURE_COUNT;i++){if(i)s+=',';s+='[';s+=unsigned(pictureW[i]);s+=',';s+=unsigned(pictureH[i]);s+=']';}s+=']';}
