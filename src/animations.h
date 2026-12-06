#pragma once
// PMA1: 4-byte magic, count, then count records: little-endian ms + RGB888 32x32.
constexpr uint8_t MAX_ANIM_FRAMES=64;
constexpr size_t ANIM_RECORD=PICTURE_BYTES+2, ANIM_HEADER=5;
static uint8_t animationW[ANIMATION_COUNT]={},animationH[ANIMATION_COUNT]={};
static size_t animRecord(unsigned w,unsigned h){return imageBytes(w,h)+2;}
static uint8_t *animationData[ANIMATION_COUNT]={};
static uint8_t animationFrames[ANIMATION_COUNT]={},animationPresent=0,animationPlaylist=0;
static const char* const animationNames[]={"Моя анимация 1","Моя анимация 2","Моя анимация 3","Моя анимация 4"};
static bool sceneAvailable(uint8_t i){if(i<SCENES)return true;if(i<ANIMATION_FIRST)return picturePresent&(1U<<(i-SCENES));return i<TOTAL_SCENES&&(animationPresent&(1U<<(i-ANIMATION_FIRST)));}
static bool sceneEnabled(uint8_t i){if(i<SCENES)return playlist&(1UL<<i);if(i<ANIMATION_FIRST)return picturePresent&picturePlaylist&(1U<<(i-SCENES));return i<TOTAL_SCENES&&(animationPresent&animationPlaylist&(1U<<(i-ANIMATION_FIRST)));}
static const char* sceneName(uint8_t i){return i<SCENES?names[i]:i<ANIMATION_FIRST?pictureNames[i-SCENES]:i<TOTAL_SCENES?animationNames[i-ANIMATION_FIRST]:"Unknown";}
static String animationPath(uint8_t i){return String("/pmanim")+String(unsigned(i))+".pma";}
static uint16_t frameDelay(const uint8_t *p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
static bool validAnimDelay(uint16_t d){return d>=40&&d<=10000;}
static void saveAnimationPlaylist(){if(prefsOK)prefs.putUChar("animList",animationPlaylist);}
static uint8_t* readAnimation(const String &path,uint8_t &count,uint8_t &w,uint8_t &h){File f=LittleFS.open(path,"r");if(!f)return nullptr;uint8_t head[5];if(f.read(head,5)!=5||!head[4]||head[4]>MAX_ANIM_FRAMES)return nullptr;w=h=32;unsigned header=5;if(!memcmp(head,"PMA2",4)){uint8_t dim[2];if(f.read(dim,2)!=2||!validSide(dim[0])||!validSide(dim[1]))return nullptr;w=dim[0];h=dim[1];header=7;}else if(memcmp(head,"PMA1",4))return nullptr;size_t record=animRecord(w,h),len=size_t(head[4])*record;if(f.size()!=header+len)return nullptr;auto *b=(uint8_t*)ps_malloc(len);if(!b)return nullptr;if(f.read(b,len)!=len){free(b);return nullptr;}for(unsigned j=0;j<head[4];j++)if(!validAnimDelay(frameDelay(b+j*record))){free(b);return nullptr;}count=head[4];return b;}

static void scanAnimations(){
  animationPresent=0;for(uint8_t i=0;i<ANIMATION_COUNT;i++){
    free(animationData[i]);animationData[i]=nullptr;animationFrames[i]=0;if(!pictureFS)continue;
    String p=animationPath(i),b=p+".bak",tmp=p+".tmp";uint8_t n=0;auto *data=readAnimation(p,n,animationW[i],animationH[i]);
    if(data){if(LittleFS.exists(b))LittleFS.remove(b);}else if((data=readAnimation(b,n,animationW[i],animationH[i]))){if(LittleFS.exists(p))LittleFS.remove(p);LittleFS.rename(b,p);}
    if(data){animationData[i]=data;animationFrames[i]=n;animationPresent|=1U<<i;}if(LittleFS.exists(tmp))LittleFS.remove(tmp);
  }animationPlaylist&=animationPresent;
}
static void animationsBegin(){animationPlaylist=prefsOK?prefs.getUChar("animList",0):0;scanAnimations();}
static bool writeAnimation(uint8_t i,uint8_t *data,uint8_t n,uint8_t w=32,uint8_t hgt=32){
  if(!pictureFS||i>=ANIMATION_COUNT||!n||n>MAX_ANIM_FRAMES||!data||!validSide(w)||!validSide(hgt))return false;
  String p=animationPath(i),tmp=p+".tmp",bak=p+".bak";
  if(LittleFS.exists(bak)){if(!LittleFS.exists(p)){if(!LittleFS.rename(bak,p))return false;}else if(!LittleFS.remove(bak))return false;}
  File f=LittleFS.open(tmp,"w");if(!f)return false;uint8_t head[]={ 'P','M','A',uint8_t(w==32&&hgt==32?'1':'2'),n,w,hgt };size_t header=w==32&&hgt==32?5:7,len=size_t(n)*animRecord(w,hgt);bool ok=f.write(head,header)==header&&f.write(data,len)==len;f.flush();f.close();
  if(!ok){LittleFS.remove(tmp);return false;}bool old=LittleFS.exists(p);if(old&&!LittleFS.rename(p,bak)){LittleFS.remove(tmp);return false;}if(!LittleFS.rename(tmp,p)){if(old)LittleFS.rename(bak,p);LittleFS.remove(tmp);return false;}if(old)LittleFS.remove(bak);
  free(animationData[i]);animationData[i]=data;animationFrames[i]=n;animationW[i]=w;animationH[i]=hgt;animationPresent|=1U<<i;return true;
}
static bool eraseAnimation(uint8_t i){if(!pictureFS||i>=ANIMATION_COUNT)return false;String p=animationPath(i);if(LittleFS.exists(p+".bak")&&!LittleFS.remove(p+".bak"))return false;if(LittleFS.exists(p)&&!LittleFS.remove(p))return false;free(animationData[i]);animationData[i]=nullptr;animationFrames[i]=0;animationPresent&=~(1U<<i);animationPlaylist&=animationPresent;saveAnimationPlaylist();return true;}
static void drawAnimation(uint8_t i,uint32_t t){if(i>=ANIMATION_COUNT||!animationData[i])return;uint8_t n=animationFrames[i];auto *p=animationData[i];size_t record=animRecord(animationW[i],animationH[i]);uint32_t total=0;for(uint8_t j=0;j<n;j++)total+=frameDelay(p+j*record);if(!total)return;t%=total;for(uint8_t j=0;j<n;j++,p+=record){uint16_t d=frameDelay(p);if(t<d){nativeRGB=p+2;nativeW=animationW[i];nativeH=animationH[i];if(nativeW==32&&nativeH==32){for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){size_t k=3*(y*32+x);px(x,y,CRGB(nativeRGB[k],nativeRGB[k+1],nativeRGB[k+2]));}}return;}t-=d;}}
static void appendAnimations(String &s){s+=",\"animationPresent\":";s+=unsigned(animationPresent);s+=",\"animationPlaylist\":";s+=unsigned(animationPlaylist);s+=",\"animationFrames\":[";for(uint8_t i=0;i<ANIMATION_COUNT;i++){if(i)s+=',';s+=unsigned(animationFrames[i]);}s+=']';}
// One bounded staged upload. Existing slot stays untouched until successful commit.
struct AnimationUpload{uint8_t *data=nullptr;uint32_t id=0,last=0;uint8_t slot=0,count=0,received=0,w=32,h=32;};static AnimationUpload animUpload;
static void clearAnimationUpload(){free(animUpload.data);animUpload=AnimationUpload{};}
static void animationUploadTick(){if(animUpload.data&&millis()-animUpload.last>60000)clearAnimationUpload();}

static void appendAnimDims(String &s){s+=",\"animationDims\":[";for(unsigned i=0;i<ANIMATION_COUNT;i++){if(i)s+=',';s+='[';s+=unsigned(animationW[i]);s+=',';s+=unsigned(animationH[i]);s+=']';}s+=']';}
