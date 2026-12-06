#pragma once
// Stable scene IDs and on-disk files are intentionally unchanged.
static uint8_t sceneOrder[TOTAL_SCENES]={},sceneDuration[TOTAL_SCENES]={};
static String customNames[PICTURE_COUNT+ANIMATION_COUNT];
static String deviceName,scrollText="С НОВЫМ ГОДОМ 2027!";
static uint8_t orientation=0,brightnessCap=10,bootMode=0;
static bool wdtReady=false;
static bool holidayEnabled=false,safeMode=false,thermalTrip=false,heapTrip=false;
static bool holidayWindow=false,holidayCanceled=false;
static uint8_t healthCap=10;
static bool outputLocked(){return matrixConfigError||safeMode||thermalTrip||heapTrip;}
static void cancelHoliday(){if(holidayWindow)holidayCanceled=true;}
static const char* extraModeName(Mode m){switch(m){case CLOCK:return "Часы";case SCROLL:return "Бегущая строка";case COUNTDOWN:return "До Нового года";case SPECIAL:return "Новогодняя ночь";default:return "Диагностика";}}
static const char* displaySceneName(uint8_t i){if(i>=SCENES&&i<TOTAL_SCENES&&customNames[i-SCENES].length())return customNames[i-SCENES].c_str();return sceneName(i);}
// CSV is intentionally a small bounded numeric format (no JSON parser required).
static bool parseList(const String &s,uint8_t *out,size_t count,unsigned maxValue,bool permutation){
  bool seen[TOTAL_SCENES]={};size_t j=0;unsigned v=0,digits=0;
  for(size_t i=0;i<=s.length();i++){char c=i<s.length()?s[i]:',';
    if(c>='0'&&c<='9'){if(++digits>3)return false;v=v*10+c-'0';if(v>maxValue)return false;}
    else if(c==','){if(!digits||j>=count||(permutation&&(v>=count||seen[v])))return false;if(permutation)seen[v]=true;out[j++]=v;v=digits=0;}
    else return false;
  }return j==count;
}
static String listCSV(const uint8_t *p,size_t n){String s;for(size_t i=0;i<n;i++){if(i)s+=',';s+=unsigned(p[i]);}return s;}
static bool safeText(const String &s,size_t maxBytes,bool allowEmpty=false){
  if(s.length()>maxBytes||(!allowEmpty&&!s.length()))return false;
  // Printable ASCII and valid UTF-8 only; reject controls, overlong and surrogate encodings.
  for(size_t i=0;i<s.length();){uint8_t a=s[i++];if(a<128){if(a<32||a==127)return false;continue;}unsigned n;uint32_t cp;
    if(a>=0xc2&&a<=0xdf){n=1;cp=a&31;}else if(a>=0xe0&&a<=0xef){n=2;cp=a&15;}else if(a>=0xf0&&a<=0xf4){n=3;cp=a&7;}else return false;
    unsigned k=n;if(i+n>s.length())return false;while(n--){uint8_t b=s[i++];if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}if((k==2&&cp<0x800)||(k==3&&cp<0x10000)||(cp>=0xd800&&cp<=0xdfff)||cp>0x10ffff)return false;
  }return true;
}
static void loadSystemSettings(){
  for(uint8_t i=0;i<TOTAL_SCENES;i++){sceneOrder[i]=i;sceneDuration[i]=0;}
  if(!prefsOK)return;
  uint8_t temp[TOTAL_SCENES];if(parseList(prefs.getString("order92",""),temp,TOTAL_SCENES,TOTAL_SCENES-1,true))memcpy(sceneOrder,temp,sizeof(temp));
  if(parseList(prefs.getString("dur92",""),temp,TOTAL_SCENES,120,false)){bool ok=true;for(auto v:temp)if(v&&v<5)ok=false;if(ok)memcpy(sceneDuration,temp,sizeof(temp));}
  for(uint8_t i=0;i<PICTURE_COUNT+ANIMATION_COUNT;i++){String key=String("title")+String(i);String v=prefs.getString(key.c_str(),"");if(safeText(v,60,true))customNames[i]=v;}
  deviceName=prefs.getString("devName","");if(!safeText(deviceName,48,true))deviceName="";
  scrollText=prefs.getString("scroll92","С НОВЫМ ГОДОМ 2027!");if(!safeText(scrollText,160))scrollText="С НОВЫМ ГОДОМ 2027!";
  orientation=prefs.getUChar("orient92",0);if(orientation>3)orientation=0;
  brightnessCap=prefs.getUChar("cap92",10);if(brightnessCap<1||brightnessCap>10)brightnessCap=10;
  bootMode=prefs.getUChar("boot92",0);if(bootMode>1)bootMode=0;
  holidayEnabled=prefs.getBool("holiday92",false);
  brightnessPct=min(brightnessPct,brightnessCap);
}
static void saveSystemSettings(){if(!prefsOK)return;prefs.putString("devName",deviceName);prefs.putString("scroll92",scrollText);prefs.putUChar("orient92",orientation);prefs.putUChar("cap92",brightnessCap);prefs.putUChar("boot92",bootMode);prefs.putBool("holiday92",holidayEnabled);}
static void saveLibraryOrder(){if(prefsOK){prefs.putString("order92",listCSV(sceneOrder,TOTAL_SCENES));prefs.putString("dur92",listCSV(sceneDuration,TOTAL_SCENES));}}
static uint8_t orderedScene(uint8_t from,int dir,bool onlyEnabled){
  int p=0;for(int i=0;i<TOTAL_SCENES;i++)if(sceneOrder[i]==from){p=i;break;}
  for(int n=1;n<=TOTAL_SCENES;n++){uint8_t i=sceneOrder[(p+dir*n+TOTAL_SCENES)%TOTAL_SCENES];if(onlyEnabled?sceneEnabled(i):sceneAvailable(i))return i;}return 0;
}
static uint32_t durationFor(uint8_t i){return 1000UL*(i<TOTAL_SCENES&&sceneDuration[i]?sceneDuration[i]:durationSec);}
