#include <Arduino.h>
#include <FastLED.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <esp_system.h>

constexpr uint8_t DATA_PIN=4, BUTTON_PIN=10;
constexpr uint16_t N=1024, POWER_MA=4000;
constexpr uint32_t FRAME_MS=40, FADE_MS=650;
CRGB leds[N];
constexpr uint8_t tileMap[2][2]={{1,2},{0,3}};
uint16_t xy(uint8_t x,uint8_t y){
  uint8_t col=15-x%16,row=y%16;
  return uint16_t(tileMap[y/16][x/16])*256+uint16_t(col)*16+((col&1)?row:15-row);
}
void px(int x,int y,CRGB c){if(x>=0&&x<32&&y>=0&&y<32)leds[xy(x,y)]=c;}
void box(int x,int y,int w,int h,CRGB c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)px(i,j,c);}
void line(int x,int y,int X,int Y,CRGB c){
  int dx=abs(X-x),sx=x<X?1:-1,dy=-abs(Y-y),sy=y<Y?1:-1,err=dx+dy;
  for(;;){px(x,y,c);if(x==X&&y==Y)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
void disk(int x,int y,int r,CRGB c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)px(x+i,y+j,c);}
void tri(int x,int y,int h,CRGB c){for(int j=0;j<h;j++){int w=j*2/3;box(x-w,y+j,2*w+1,1,c);}}
uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
CRGB dim(CRGB c,uint8_t b){c.nscale8_video(b);return c;}
const CRGB snow(140,180,240),white(210,230,255), gold(255,155,25), red(230,18,8), green(0,125,32), darkgreen(0,65,20), blue(25,65,220), brown(130,53,12);
void flakes(uint32_t t,int count=30){for(int i=0;i<count;i++){uint32_t s=mix(i+177);int speed=110+s%190;int step=t/speed;int x=(int((s>>8)%32)+(step/5)*(i%3-1))%32;if(x<0)x+=32;int y=((s>>16)%32+step)%32;px(x,y,dim(snow,100+s%156));}}
void star(int x,int y,CRGB c){line(x-2,y,x+2,y,c);line(x,y-2,x,y+2,c);px(x,y,white);}
void gift(int x,int y,int w,int h,CRGB c){box(x,y,w,h,c);box(x+w/2,y,1,h,gold);box(x,y+1,w,1,gold);px(x+w/2-1,y-1,gold);px(x+w/2+1,y-1,gold);}
void tree(uint32_t t){
  flakes(t,24);box(14,24,4,5,brown);
  for(int i=2;i>=0;i--)tri(15,5+i*6,10, i==1?darkgreen:green);
  star(15,3,dim(gold,180+(t/18)%76));
  const uint8_t p[][2]={{15,7},{13,11},{17,11},{11,15},{16,15},{19,17},{9,22},{14,21},{21,23},{16,25}};
  const CRGB colors[]={red,gold,blue,CRGB(230,35,180)};
  for(unsigned i=0;i<sizeof(p)/sizeof(p[0]);i++)px(p[i][0],p[i][1],colors[(i+t/480)%4]);
  gift(4,26,6,5,red);gift(22,25,6,6,blue);
}
void snowman(uint32_t t){
  flakes(t,33);box(0,29,32,3,CRGB(35,65,95));disk(15,24,7,white);disk(15,14,6,white);disk(15,6,4,white);
  box(11,1,9,2,CRGB(25,35,75));box(10,3,11,1,blue);box(11,4,9,1,CRGB(30,40,70));
  if(t%4000<3700){px(13,6,CRGB::Black);px(17,6,CRGB::Black);}box(15,7,4,1,gold);px(14,9,CRGB::Black);px(16,9,CRGB::Black);
  box(9,11,13,2,red);box(19,12,2,5,red);px(15,16,blue);px(15,21,blue);px(15,25,blue);
  line(9,14,4,10,brown);line(21,14,26,((t/450)%2)?8:11,brown);
}
void cabin(uint32_t t){
  disk(25,5,3,CRGB(210,210,120));tri(4,8,17,darkgreen);tri(28,11,16,green);box(0,27,32,5,CRGB(45,80,120));
  box(9,17,15,12,brown);for(int y=0;y<8;y++)box(16-y,10+y,2*y+1,1,white);
  box(20,7,3,6,brown);for(int i=0;i<4;i++){int y=6-((t/200+i*2)%7);px(21+(6-y)/3,y,CRGB(70,80,100));}
  box(14,22,4,7,CRGB(65,20,7));CRGB glow=dim(gold,180+mix(t/250)%76);box(10,19,3,4,glow);box(19,19,3,4,glow);
  line(11,19,11,22,brown);line(20,19,20,22,brown);flakes(t,30);
}
void santa(uint32_t t){
  flakes(t,18);disk(15,18,10,red);disk(15,15,8,white);disk(15,12,6,CRGB(255,145,85));
  tri(15,1,9,red);box(7,8,17,3,white);disk(15,1,2,white);
  if(t%3600<3350){px(12,12,CRGB::Black);px(18,12,CRGB::Black);}disk(15,14,1,red);
  box(10,16,11,2,white);box(13,18,5,1,red);box(9,23,13,3,CRGB(25,20,35));box(14,23,4,3,gold);px(15,24,CRGB::Black);
  disk(25,17+int((t/350)%2),3,red);disk(26,15+int((t/350)%2),2,white);
}
void presents(uint32_t t){
  flakes(t,16);uint32_t p=t%5000;int lift=p<1200?0:p<1800?(p-1200)/120:p<3500?5:p<4100?(4100-p)/120:0;
  box(7,17,18,12,red);box(14,17,4,12,gold);box(6,14-lift,20,4,red);box(14,14-lift,4,4,gold);
  line(15,13-lift,11,9-lift,gold);line(16,13-lift,20,9-lift,gold);
  if(p>1500&&p<4200){for(int i=0;i<24;i++){uint32_t s=mix(i+51);int age=(p-1500)/75-int(s%12);if(age<0)continue;int x=15+(int((s>>8)%9)-4)*age/5;int y=14-age+(age*age)/85;px(x,y,dim(CHSV(s%255,210,255),200));}}
}
void crystal(uint32_t t){
  float a=float(t%10000)*6.2831853f/10000.0f;disk(15,15,2,white);
  for(int k=0;k<6;k++){float q=a+k*1.04719755f;float cx=cosf(q),sy=sinf(q);int x=15+lroundf(13*cx),y=15+lroundf(13*sy);line(15,15,x,y,snow);
    for(int r=6;r<=10;r+=4){int bx=15+lroundf(r*cx),by=15+lroundf(r*sy);for(int side=-1;side<=1;side+=2){float b=q+side*1.04719755f;line(bx,by,bx+lroundf(4*cosf(b)),by+lroundf(4*sinf(b)),white);}}}
}
void candle(uint32_t t){
  box(11,15,10,15,CRGB(150,55,14));box(12,16,2,13,gold);box(11,15,10,2,CRGB(220,120,40));px(16,14,CRGB(35,20,10));
  int shift=int(mix(t/180)%3)-1;for(int y=3;y<=13;y++){int r=(y-3)/2;if(y>10)r=13-y;box(16+shift-r,y,2*r+1,1,CRGB(235,50+y*7,8));}disk(16,11,2,white);
  for(int i=0;i<9;i++){int x=(mix(i+85)%32),y=2+((mix(i)>>8)%10+t/220)%12;if(x<10||x>22)px(x,y,dim(gold,65));}
  for(int x=2;x<30;x++)px(x,30,darkgreen);px(5,29,red);px(26,29,red);
}
void fireworks(uint32_t t){
  for(int k=0;k<3;k++){uint32_t p=(t+k*710)%2500;uint32_t seed=mix((t+k*710)/2500+k*91);int x=7+seed%19,y=5+(seed>>8)%13;
    if(p<500){px(x,31-(31-y)*p/500,gold);continue;}
    float r=(p-500)*0.0075f;uint8_t b=uint8_t(255-(p-500)*240/2000);
    for(int i=0;i<13;i++){float a=i*6.2831853f/13;int X=x+lroundf(r*cosf(a)),Y=y+lroundf(r*sinf(a)+r*r/60);px(X,Y,dim(CHSV((seed+i*4)%255,220,255),b));}
  }
}
const uint8_t digits[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
void year(uint32_t t){flakes(t,35);const int n[]={2,0,2,7};for(int d=0;d<4;d++)for(int y=0;y<5;y++)for(int x=0;x<3;x++)if(digits[n[d]][y]&(4>>x))box(1+d*8+x*2,11+y*2,2,2,dim(gold,190+(t/25+d*10)%66));star(15,5,white);star(15,27,white);}
#include "christmas_extra.h"
#include "ussr_scenes.h"
using Scene=void(*)(uint32_t);
const Scene scenes[]={tree,snowman,cabin,santa,presents,crystal,candle,fireworks,year,
  reindeer,bell,ornament,candy,vdnkh,stocking,sputnik,bear,rubyStar,wreath,lantern,kremlinTower,train,sleigh,owl,aurora,forest,frost,snowglobe,fireplace,clockScene};
const char* names[]={"TREE","SNOWMAN","CABIN","SANTA","PRESENTS","CRYSTAL","CANDLE","FIREWORKS","2027",
  "REINDEER","BELL","ORNAMENT","CANDY CANE","VDNKH ROCKET","STOCKING","SPUTNIK","POLAR BEAR","RUBY STAR","WREATH","LANTERN","SPASSKAYA TOWER","TRAIN","SLEIGH","OWL","AURORA","FOREST","FROST","SNOW GLOBE","FIREPLACE","DECORATIVE CLOCK"};
constexpr uint8_t SCENES=sizeof(scenes)/sizeof(scenes[0]);
static_assert(SCENES==30,"Expected 30 scenes");
static_assert(sizeof(names)/sizeof(names[0])==SCENES,"Scene names must match");
// Control state: only the main loop mutates rendering and web state.
enum Mode:uint8_t{OFF,AUTO,SINGLE,GEOMETRY,SCAN,WALK,CLOCK,SCROLL,COUNTDOWN,SPECIAL};
Mode mode=OFF;
constexpr uint32_t ALL_SCENES=(1UL<<SCENES)-1;
constexpr uint8_t MAX_BRIGHTNESS_PCT=10;
uint8_t scene=0,brightnessPct=2,durationSec=20;
uint16_t speedPct=100;
uint32_t playlist=ALL_SCENES,started=0,lastFrame=0,changed=0,pressed=0,animTime=0,animRemainder=0;
bool shuffle=false,raw=HIGH,stable=HIGH,held=false;
Preferences prefs;
WebServer server(80);
String apName,accessKey,staSsid,staPassword;
bool prefsOK=false,networkPending=false;
uint32_t networkAt=0;
IPAddress lastIP;
#include "web_ui.h"
#include "matrix.h"
#include "pictures.h"
#include "animations.h"
#include "system_core.h"
static void renderExtra(uint32_t t);
static void feedWatchdog();
static void logEvent(const char *msg);

uint8_t firstScene(){for(uint8_t i:sceneOrder)if(sceneEnabled(i))return i;return 0;}
uint8_t stepScene(uint8_t from,int dir,bool randomize){
  if(randomize&&shuffle){uint8_t choices[TOTAL_SCENES],count=0;for(uint8_t i=0;i<TOTAL_SCENES;i++)if(i!=from&&sceneEnabled(i))choices[count++]=i;if(count)return choices[esp_random()%count];}
  return orderedScene(from,dir,true);
}
void select(Mode m,uint8_t s=0){if(outputLocked()&&m!=OFF)m=OFF;mode=m;scene=sceneAvailable(s)?s:0;if(m==AUTO&&!sceneEnabled(scene))scene=firstScene();started=millis();lastFrame=started;animTime=animRemainder=0;fill_solid(leds,N,CRGB::Black);if(m==OFF){clearPhysical();FastLED.show();}Serial.printf("Mode %u | scene %u: %s\n",unsigned(mode),unsigned(scene+1),sceneName(scene));}
void nextScene(int dir){if(mode==SINGLE){select(SINGLE,orderedScene(scene,dir,false));}else if(mode==AUTO)select(AUTO,stepScene(scene,dir,false));else select(AUTO,firstScene());}
void geometry(){line(0,0,31,0,white);line(0,31,31,31,white);line(0,0,0,31,white);line(31,0,31,31,white);line(0,15,31,15,gold);line(15,0,15,31,gold);line(1,1,30,30,blue);box(0,0,3,3,red);box(29,0,3,3,green);box(0,29,3,3,blue);box(29,29,3,3,gold);}
// Conservative current estimate, in addition to FastLED's built-in limiter.
// This is not measurement or hardware protection. 1 mA idle per LED, 20 mA/channel.
uint8_t limitedBrightness(uint8_t requested){uint32_t sum=0;for(auto &p:leds)sum+=uint32_t(p.r)+p.g+p.b;if(!sum)return requested;uint32_t maxB=(uint64_t(POWER_MA-N)*255*255)/(uint64_t(sum)*20);return uint8_t(min(uint32_t(requested),maxB));}
uint32_t diagFrames=0;
void render(){
  uint32_t now=millis(),dt=now-lastFrame;if(mode==OFF||dt<FRAME_MS)return;
  lastFrame=now;uint32_t t=now-started,sceneMs=durationFor(scene);
  if(mode==AUTO&&t>=sceneMs){scene=stepScene(scene,1,true);started=now;t=0;sceneMs=durationFor(scene);animTime=animRemainder=0;dt=0;Serial.printf("Scene %u: %s\n",unsigned(scene+1),sceneName(scene));}
  uint64_t scaled=uint64_t(dt)*speedPct+animRemainder;animTime+=scaled/100;animRemainder=scaled%100;
  nativeRGB=nullptr;fill_solid(leds,N,CRGB::Black);uint8_t b=(uint16_t(min(brightnessPct,min(brightnessCap,healthCap)))*255+50)/100;
  if(mode==AUTO||mode==SINGLE){if(scene<SCENES)scenes[scene](animTime);else if(scene<ANIMATION_FIRST)drawPicture(scene-SCENES);else drawAnimation(scene-ANIMATION_FIRST,animTime);if(mode==AUTO){if(t<FADE_MS)b=uint32_t(b)*t/FADE_MS;else if(t>sceneMs-FADE_MS)b=uint32_t(b)*(sceneMs-t)/FADE_MS;}}
  else if(mode!=GEOMETRY&&mode!=SCAN&&mode!=WALK)renderExtra(animTime);
  if(mode==GEOMETRY)nativeGeometry();else if(mode==SCAN){clearPhysical();unsigned p=(t/120)%(matrix93.w+matrix93.h);if(p<matrix93.w){for(unsigned y=0;y<matrix93.h;y++)physicalPx(p,y,green);}else{for(unsigned x=0;x<matrix93.w;x++)physicalPx(x,p-matrix93.w,blue);}}else if(mode==WALK){clearPhysical();physical[(t/80)%physicalCount]=red;}else composePhysical(orientation);
  uint32_t sum=0;for(unsigned i=0;i<physicalCount;i++)sum+=uint32_t(physical[i].r)+physical[i].g+physical[i].b;uint32_t maxB=sum?(uint64_t(POWER_MA-physicalCount)*255*255)/(uint64_t(sum)*20):255;FastLED.setBrightness(uint8_t(min(uint32_t(b),maxB)));FastLED.show();
  diagFrames++;
}
void loadSettings(){
  prefsOK=prefs.begin("pixelmagic",false);
  if(prefsOK){brightnessPct=prefs.getUChar("bright",2);durationSec=prefs.getUChar("duration",20);speedPct=prefs.getUShort("speed",100);playlist=prefs.getUInt("playlist",ALL_SCENES)&ALL_SCENES;shuffle=prefs.getBool("shuffle",false);staSsid=prefs.getString("ssid","");staPassword=prefs.getString("wpass","");accessKey=prefs.getString("key","");}
  if(brightnessPct<1||brightnessPct>MAX_BRIGHTNESS_PCT)brightnessPct=2;if(durationSec<5||durationSec>120)durationSec=20;if(speedPct<50||speedPct>200)speedPct=100;
  if(accessKey.length()!=12){char key[13];snprintf(key,sizeof(key),"%08lX%04lX",(unsigned long)esp_random(),(unsigned long)(esp_random()&0xffff));accessKey=key;if(prefsOK)prefs.putString("key",accessKey);}
  char suffix[13];snprintf(suffix,sizeof(suffix),"%012llX",(unsigned long long)(ESP.getEfuseMac()&0xffffffffffffULL));apName=String("PixelMagic-")+String(suffix+6);
}
void saveSettings(){if(!prefsOK)return;prefs.putUChar("bright",brightnessPct);prefs.putUChar("duration",durationSec);prefs.putUShort("speed",speedPct);prefs.putUInt("playlist",playlist);prefs.putBool("shuffle",shuffle);}
void networkInfo(){Serial.printf("Wi-Fi AP: %s\nPassword / web login password: %s\nWeb user: admin\nAP URL: http://%s/\n",apName.c_str(),accessKey.c_str(),WiFi.softAPIP().toString().c_str());if(WiFi.status()==WL_CONNECTED)Serial.printf("LAN URL: http://%s/\n",WiFi.localIP().toString().c_str());}
void joinNetwork(){WiFi.disconnect(false,false);if(staSsid.length()){WiFi.begin(staSsid.c_str(),staPassword.c_str());Serial.println("Wi-Fi STA connecting...");}}
String quoteJSON(const String &value){String s="\"";for(unsigned i=0;i<value.length();i++){unsigned char c=value[i];if(c=='"'||c=='\\'){s+='\\';s+=char(c);}else if(c<32){char q[7];snprintf(q,sizeof(q),"\\u%04x",c);s+=q;}else s+=char(c);}s+='"';return s;}
bool auth(bool post=false){if(!server.authenticate("admin",accessKey.c_str())){server.requestAuthentication();return false;}server.sendHeader("Cache-Control","no-store");if(post&&server.header("X-PixelMagic")!="1"){server.send(403,"text/plain","Forbidden");return false;}return true;}
bool numberArg(const char* key,uint32_t lo,uint32_t hi,uint32_t &out){if(!server.hasArg(key))return false;String s=server.arg(key);if(!s.length()||s.length()>10)return false;uint64_t n=0;for(unsigned i=0;i<s.length();i++){char c=s[i];if(c<'0'||c>'9')return false;n=n*10+c-'0';if(n>hi)return false;}if(n<lo)return false;out=n;return true;}
#include "schedule.h"
#include "diagnostics.h"
#include "special.h"
bool statusEnabled=true,statusNight=true;
uint8_t statusBrightness=2;
void setStatusOptions(uint8_t brightness,bool night);
void setStatusLED(bool enabled);
void statusTick();
#include "ota.h"
#include "mqtt_ha.h"
#include "status_led.h"
#include "reliability.h"
void state(){String s;s.reserve(1800);s="{\"version\":\"0.9.5\",\"mode\":";s+=unsigned(mode);s+=",\"scene\":";s+=unsigned(scene);s+=",\"brightness\":";s+=unsigned(brightnessPct);s+=",\"maxBrightness\":";s+=unsigned(brightnessCap);s+=",\"duration\":";s+=unsigned(durationSec);s+=",\"speed\":";s+=unsigned(speedPct);s+=",\"playlist\":";s+=playlist;s+=",\"shuffle\":";s+=(shuffle?"true":"false");s+=",\"ap\":";s+=quoteJSON(apName);s+=",\"ssid\":";s+=quoteJSON(staSsid);s+=",\"ip\":";s+=quoteJSON(WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():String(""));s+=",\"nvs\":";s+=(prefsOK?"true":"false");appendTimeState(s);appendMqttState(s);appendDiagnostics(s);appendStatusLED(s);appendPictures(s);appendAnimations(s);appendSystem(s);appendMatrix(s);appendPictureDims(s);appendAnimDims(s);s+="}";server.send(200,"application/json",s);}
void bad(){server.send(400,"text/plain; charset=utf-8","Некорректные параметры");}

static bool imageDimArgs(uint32_t &w,uint32_t &h){w=h=32;if(!server.hasArg("w")&&!server.hasArg("h"))return true;return numberArg("w",16,48,w)&&numberArg("h",16,48,h)&&validSide(w)&&validSide(h);}
#include "animation_api.h"
#include "system_api.h"
void startWeb(){
  WiFi.persistent(false);WiFi.mode(WIFI_AP_STA);WiFi.setAutoReconnect(true);
  if(!WiFi.softAP(apName.c_str(),accessKey.c_str()))Serial.println("ERROR: AP start failed");
  networkInfo();if(staSsid.length())joinNetwork();
  const char* headers[]={"X-PixelMagic","X-PixelMagic-Size","X-PixelMagic-MD5"};server.collectHeaders(headers,3);
  server.on("/",HTTP_GET,[]{if(auth())server.send_P(200,"text/html; charset=utf-8",WEB_PAGE);});
  server.on("/settings",HTTP_GET,[]{if(auth())server.send_P(200,"text/html; charset=utf-8",WEB_PAGE);});
  server.on("/api/state",HTTP_GET,[]{if(auth())state();});
  server.on("/api/frame",HTTP_GET,[]{if(!auth())return;static uint8_t frame[MAX_RGB_BYTES];for(unsigned i=0;i<physicalCount;i++){auto p=physical[physicalMap[i]];frame[3*i]=p.r;frame[3*i+1]=p.g;frame[3*i+2]=p.b;}server.send_P(200,"application/octet-stream",reinterpret_cast<const char*>(frame),physicalCount*3);});
  server.on("/api/control",HTTP_POST,[]{if(!auth(true))return;String a=server.arg("action");uint32_t i;if(a=="off")manualSelect(OFF,scene);else if(a=="auto")manualSelect(AUTO,scene);else if(a=="next")manualNext(1);else if(a=="prev")manualNext(-1);else if(a=="geometry")manualSelect(GEOMETRY);else if(a=="scan")manualSelect(SCAN);else if(a=="walk")manualSelect(WALK);else if(a=="clock")manualSelect(CLOCK,scene);else if(a=="scroll")manualSelect(SCROLL,scene);else if(a=="countdown")manualSelect(COUNTDOWN,scene);else if(a=="scene"&&numberArg("scene",0,TOTAL_SCENES-1,i)&&sceneAvailable(i))manualSelect(SINGLE,i);else return bad();state();});
  server.on("/api/settings",HTTP_POST,[]{if(!auth(true))return;uint32_t b,d,s,p,h;if(!numberArg("brightness",1,brightnessCap,b)||!numberArg("duration",5,120,d)||!numberArg("speed",50,200,s)||!numberArg("playlist",0,ALL_SCENES,p)||!numberArg("shuffle",0,1,h))return bad();
    if(!p&&!picturePlaylist&&!animationPlaylist)return bad();
    bool different=b!=brightnessPct||d!=durationSec||s!=speedPct||p!=playlist||bool(h)!=shuffle;brightnessPct=b;durationSec=d;speedPct=s;playlist=p;shuffle=h;if(mode==AUTO&&!sceneEnabled(scene))select(AUTO,firstScene());if(different)saveSettings();state();});
  server.on("/api/wifi",HTTP_POST,[]{if(!auth(true))return;if(!server.hasArg("ssid")||!server.hasArg("password"))return bad();String ssid=server.arg("ssid"),pass=server.arg("password");if(ssid.length()>32||pass.length()>63||(pass.length()&&pass.length()<8)||(!ssid.length()&&pass.length()))return bad();staSsid=ssid;staPassword=pass;if(prefsOK){prefs.putString("ssid",ssid);prefs.putString("wpass",pass);}networkPending=true;networkAt=millis();state();});
  server.on("/api/schedule",HTTP_POST,[]{if(!auth(true))return;uint32_t en,days,z,on,off;if(!numberArg("enabled",0,1,en)||!numberArg("days",1,127,days)||!numberArg("zone",0,TZ_COUNT-1,z)||!numberArg("on",0,1439,on)||!numberArg("off",0,1439,off)||on==off)return bad();
    bool different=schedule.enabled!=bool(en)||schedule.days!=days||schedule.zone!=z||schedule.on!=on||schedule.off!=off;
    schedule.enabled=en;schedule.days=days;schedule.zone=z;schedule.on=on;schedule.off=off;if(different){setZone();saveSchedule();}resetSchedule();state();});
  server.on("/api/clock",HTTP_POST,[]{if(!auth(true))return;uint32_t epoch;if(!numberArg("epoch",MIN_EPOCH,MAX_EPOCH-1,epoch))return bad();struct timeval tv{};tv.tv_sec=epoch;if(settimeofday(&tv,nullptr)!=0){server.send(500,"text/plain","Clock set failed");return;}clockSource=2;lastSync=epoch;scheduleTick(true);state();});
  server.on("/api/mqtt",HTTP_POST,[]{if(!auth(true))return;uint32_t en,port,clear;if(!numberArg("enabled",0,1,en)||!numberArg("port",1,65535,port)||!numberArg("clearPassword",0,1,clear)||!server.hasArg("host")||!server.hasArg("user")||!server.hasArg("password"))return bad();
    String host=server.arg("host"),user=server.arg("user"),pass=server.arg("password");if((host.length()&&!validMqttHost(host))||(en&&!host.length())||user.length()>128||pass.length()>128||(!user.length()&&pass.length())||(clear&&pass.length()))return bad();
    if(clear||!user.length())pass="";else if(!pass.length()){if(user==mqttSettings.user)pass=mqttSettings.password;}
    bool different=mqttSettings.enabled!=bool(en)||mqttSettings.host!=host||mqttSettings.port!=port||mqttSettings.user!=user||mqttSettings.password!=pass;
    if(different){mqttSettings.enabled=en;mqttSettings.host=host;mqttSettings.port=port;mqttSettings.user=user;mqttSettings.password=pass;saveMqtt();mqttRestart=true;}state();});
  server.on("/api/status-led",HTTP_POST,[]{if(!auth(true))return;uint32_t en;if(!numberArg("enabled",0,1,en))return bad();uint32_t brightness= statusBrightness, night=statusNight;if(server.hasArg("brightness")&&!numberArg("brightness",1,20,brightness))return bad();if(server.hasArg("night")&&!numberArg("night",0,1,night))return bad();setStatusLED(bool(en));setStatusOptions(brightness,bool(night));statusTick();state();});
  server.on("/api/pictures/init",HTTP_POST,[]{if(!auth(true))return;if(!initPictures()){logEvent("LittleFS initialization failed");server.send(500,"text/plain","Storage unavailable");return;}scanAnimations();state();});
  server.on("/api/pictures/data",HTTP_GET,[]{if(!auth())return;uint32_t i;if(!numberArg("slot",0,PICTURE_COUNT-1,i))return bad();if(!(picturePresent&(1U<<i))){server.send(404,"text/plain","Empty slot");return;}server.send_P(200,"application/octet-stream",reinterpret_cast<const char*>(pictureData(i)),imageBytes(pictureW[i],pictureH[i]));});
  server.on("/api/pictures/save",HTTP_POST,[]{if(!auth(true))return;uint32_t i,cycle;if(!numberArg("slot",0,PICTURE_COUNT-1,i)||!numberArg("cycle",0,1,cycle))return bad();if(!cycle&&!playlist&&!animationPlaylist&&!(picturePlaylist&~(1U<<i)))return bad();uint32_t w,h;if(!imageDimArgs(w,h))return bad();static uint8_t data[MAX_RGB_BYTES];if(!decodePicture(server.arg("rgb"),data,imageBytes(w,h)))return bad();if(!writePicture(i,data,w,h)){logEvent("LittleFS write failed");server.send(500,"text/plain","Storage write failed");return;}if(cycle)picturePlaylist|=1U<<i;else picturePlaylist&=~(1U<<i);savePicturePlaylist();if(mode==AUTO&&!sceneEnabled(scene))select(AUTO,firstScene());mqttAnnounce.store(true);state();});
  server.on("/api/pictures/cycle",HTTP_POST,[]{if(!auth(true))return;uint32_t i,en;if(!numberArg("slot",0,PICTURE_COUNT-1,i)||!numberArg("enabled",0,1,en)||!(picturePresent&(1U<<i)))return bad();uint8_t m=en?picturePlaylist|(1U<<i):picturePlaylist&~(1U<<i);if(!playlist&&!animationPlaylist&&!m)return bad();picturePlaylist=m;savePicturePlaylist();if(mode==AUTO&&!sceneEnabled(scene))select(AUTO,firstScene());state();});
  server.on("/api/pictures/delete",HTTP_POST,[]{if(!auth(true))return;uint32_t i;if(!numberArg("slot",0,PICTURE_COUNT-1,i)||!(picturePresent&(1U<<i)))return bad();if(!playlist&&!animationPlaylist&&!(picturePlaylist&~(1U<<i)))return bad();if(!erasePicture(i)){logEvent("LittleFS delete failed");server.send(500,"text/plain","Storage delete failed");return;}if(scene==SCENES+i){if(mode==SINGLE)select(OFF,0);else if(mode==AUTO)select(AUTO,firstScene());else scene=0;}mqttAnnounce.store(true);state();});
  registerAnimationRoutes();registerSystemRoutes();
  server.on("/api/matrix",HTTP_POST,[]{if(!auth(true))return;Matrix93 m;if(!parseMatrix(server.arg("config"),m)||!prefsOK||server.arg("confirm")!="MATRIX")return bad();String cfg=matrixCSV(m);if(prefs.putString("matrix93",cfg)!=cfg.length()){server.send(500,"text/plain","NVS write failed");return;}select(OFF,scene);rebootPending=true;rebootAt=millis();server.send(200,"application/json","{\"ok\":true}");});
  server.on("/api/ota",HTTP_POST,otaFinish,otaUpload);
  server.onNotFound([](){if(auth())server.send(404,"text/plain","Not found");});server.begin();
}
void setup(){pinMode(BUTTON_PIN,INPUT_PULLUP);pinMode(DATA_PIN,OUTPUT);digitalWrite(DATA_PIN,LOW);Serial.begin(115200);loadSettings();matrixBegin();FastLED.setMaxPowerInVoltsAndMilliamps(5,POWER_MA);FastLED.setDither(0);FastLED.setBrightness(0);select(OFF);loadSystemSettings();picturesBegin();animationsBegin();if(!playlist&&!picturePlaylist&&!animationPlaylist)playlist=ALL_SCENES;loadSchedule();loadMqtt();diagBegin();statusBegin();reliabilityBegin();if(matrixConfigError)safeMode=true;healthCheck();Serial.println("PixelMagic S3 v0.9.5 | Universal Matrix | Web UI | 30 scenes");startWeb();startNtp();if(!schedule.enabled&&bootMode&&!outputLocked())select(AUTO,firstScene());Serial.println("0=off, a=auto, n=next, p=prev, 1..9/B..V=scene, ?=list, i=Wi-Fi info, g=geometry, s=scan, w=walk.");}
void loop(){
  feedWatchdog();if(rebootPending){statusTick();if(millis()-rebootAt>=1500)ESP.restart();delay(1);return;}
  scheduleTick();holidayTick();animationUploadTick();server.handleClient();afterHttp();if(rebootPending)return;if(networkPending&&millis()-networkAt>=800){networkPending=false;joinNetwork();}IPAddress ip=WiFi.localIP();if(WiFi.status()==WL_CONNECTED&&ip!=lastIP){lastIP=ip;Serial.printf("LAN URL: http://%s/\n",ip.toString().c_str());startNtp();}else if(WiFi.status()!=WL_CONNECTED)lastIP=IPAddress();
  while(Serial.available()){char c=Serial.read();if(c=='0')manualSelect(OFF,scene);else if(c=='a'||c=='A')manualSelect(AUTO,scene);else if(c>='1'&&c<='9')manualSelect(SINGLE,c-'1');else if(c>='B'&&c<='V')manualSelect(SINGLE,9+c-'B');else if(c=='?'){for(uint8_t i=0;i<SCENES;i++)Serial.printf("%c %02u %s\n",i<9?'1'+i:'B'+i-9,unsigned(i+1),names[i]);}else if(c=='n')manualNext(1);else if(c=='p')manualNext(-1);else if(c=='i')networkInfo();else if(c=='g')manualSelect(GEOMETRY);else if(c=='s')manualSelect(SCAN);else if(c=='w')manualSelect(WALK);}
  uint32_t now=millis();bool r=digitalRead(BUTTON_PIN);if(r!=raw){raw=r;changed=now;}
  if(stable!=raw&&now-changed>=35){stable=raw;if(!stable){pressed=now;held=false;}else if(!held){if(now-pressed>=2000)manualSelect(OFF,scene);else manualNext(1);}}
  if(!stable&&!held&&now-pressed>=2000){held=true;manualSelect(OFF,scene);}diagTick();reliabilityTick();render();mqttTick();statusTick();delay(1);
}
