#pragma once
// Fixed maximum allocation; hardware profile is loaded before controllers are registered.
constexpr uint8_t MAX_SIDE=48, TILE_SIDE=16, MAX_TILES=9;
constexpr uint16_t MAX_PIXELS=MAX_SIDE*MAX_SIDE;
constexpr size_t MAX_RGB_BYTES=MAX_PIXELS*3;
struct Tile93 {uint8_t channel,order,transform;};
struct Matrix93 {uint8_t w=32,h=32;Tile93 tile[MAX_TILES]={{0,1,0},{0,2,0},{0,0,0},{0,3,0}};};
static Matrix93 matrix93;
static uint16_t physicalCount=1024,physicalMap[MAX_PIXELS],channelCount[3]={1024,0,0},channelOffset[3]={0,1024,1024};
static CRGB physical[MAX_PIXELS];
static const uint8_t *nativeRGB=nullptr;static uint8_t nativeW=32,nativeH=32;
static bool matrixConfigError=false;
static bool validSide(unsigned v){return v>=16&&v<=MAX_SIDE&&v%16==0;}
static bool validMatrix(const Matrix93 &m){if(!validSide(m.w)||!validSide(m.h))return false;unsigned n=m.w*m.h/256,c[3]={};bool used[3][9]={};for(unsigned i=0;i<n;i++){auto t=m.tile[i];if(t.channel>2||t.order>=n||t.transform>7||used[t.channel][t.order])return false;used[t.channel][t.order]=true;c[t.channel]++;}if(!c[0]||(c[2]&&!c[1]))return false;for(unsigned i=0;i<3;i++)for(unsigned j=0;j<c[i];j++)if(!used[i][j])return false;return true;}
static uint16_t localPixel93(unsigned x,unsigned y,unsigned t){if(t&4)x=15-x;switch(t&3){case 1:{unsigned a=x;x=15-y;y=a;break;}case 2:x=15-x;y=15-y;break;case 3:{unsigned a=x;x=y;y=15-a;break;}}unsigned col=15-x;return col*16+((col&1)?y:15-y);}
static bool buildMatrix(const Matrix93 &m){if(!validMatrix(m))return false;matrix93=m;physicalCount=m.w*m.h;for(auto &c:channelCount)c=0;unsigned n=physicalCount/256;for(unsigned i=0;i<n;i++)channelCount[m.tile[i].channel]+=256;channelOffset[0]=0;channelOffset[1]=channelCount[0];channelOffset[2]=channelCount[0]+channelCount[1];for(unsigned y=0;y<m.h;y++)for(unsigned x=0;x<m.w;x++){auto t=m.tile[(y/16)*(m.w/16)+x/16];physicalMap[y*m.w+x]=channelOffset[t.channel]+256*t.order+localPixel93(x%16,y%16,t.transform);}return true;}
static String matrixCSV(const Matrix93 &m){String s=String(unsigned(m.w))+","+String(unsigned(m.h));for(unsigned i=0;i<m.w*m.h/256;i++){s+=',';s+=unsigned(m.tile[i].channel);s+=',';s+=unsigned(m.tile[i].order);s+=',';s+=unsigned(m.tile[i].transform);}return s;}
static bool parseMatrix(const String &s,Matrix93 &m){unsigned a[29]={},n=0,v=0,d=0;if(!s.length()||s.length()>100)return false;for(unsigned i=0;i<=s.length();i++){char c=i<s.length()?s[i]:',';if(c>='0'&&c<='9'){if(++d>2)return false;v=v*10+c-'0';}else if(c==','){if(!d||n>=29)return false;a[n++]=v;v=d=0;}else return false;}if(n<2||!validSide(a[0])||!validSide(a[1])||n!=2+3*a[0]*a[1]/256)return false;m.w=a[0];m.h=a[1];for(unsigned i=0;i<(n-2)/3;i++)m.tile[i]={(uint8_t)a[2+3*i],(uint8_t)a[3+3*i],(uint8_t)a[4+3*i]};return validMatrix(m);}
static void matrixBegin(){Matrix93 m;String s=prefsOK?prefs.getString("matrix93",""):String("");if(s.length()&&!parseMatrix(s,m)){matrixConfigError=true;m=Matrix93{};}buildMatrix(m);pinMode(4,OUTPUT);digitalWrite(4,LOW);FastLED.addLeds<WS2812B,4,GRB>(physical,channelCount[0]);if(channelCount[1]){pinMode(5,OUTPUT);digitalWrite(5,LOW);FastLED.addLeds<WS2812B,5,GRB>(physical+channelOffset[1],channelCount[1]);}if(channelCount[2]){pinMode(6,OUTPUT);digitalWrite(6,LOW);FastLED.addLeds<WS2812B,6,GRB>(physical+channelOffset[2],channelCount[2]);}fill_solid(physical,physicalCount,CRGB::Black);}
static void clearPhysical(){fill_solid(physical,physicalCount,CRGB::Black);}
static void appendMatrix(String &s){s+=",\"matrix\":{\"w\":";s+=unsigned(matrix93.w);s+=",\"h\":";s+=unsigned(matrix93.h);s+=",\"leds\":";s+=physicalCount;s+=",\"config\":\"";s+=matrixCSV(matrix93);s+="\",\"error\":";s+=(matrixConfigError?"true":"false");s+="}";}
static void physicalPx(unsigned x,unsigned y,CRGB c){physical[physicalMap[y*matrix93.w+x]]=c;}
// Preserve aspect ratio; old assets remain in their original resolution. Nearest-neighbor.
static void composePhysical(uint8_t orientation){unsigned sw=nativeRGB?nativeW:32,sh=nativeRGB?nativeH:32;unsigned rw=orientation&1?sh:sw,rh=orientation&1?sw:sh;unsigned w=matrix93.w,h=matrix93.h,dw=w,dh=h;if(w*rh<=h*rw)dh=(w*rh+rw/2)/rw;else dw=(h*rw+rh/2)/rh;unsigned ox=(w-dw)/2,oy=(h-dh)/2;clearPhysical();for(unsigned y=0;y<dh;y++)for(unsigned x=0;x<dw;x++){unsigned u=x*rw/dw,v=y*rh/dh,sx=u,sy=v;switch(orientation){case 1:sx=v;sy=sh-1-u;break;case 2:sx=sw-1-u;sy=sh-1-v;break;case 3:sx=sw-1-v;sy=u;break;}CRGB c;if(nativeRGB){size_t k=3*(sy*sw+sx);c=CRGB(nativeRGB[k],nativeRGB[k+1],nativeRGB[k+2]);}else c=leds[xy(sx,sy)];physicalPx(ox+x,oy+y,c);}}
static void nativeGeometry(){unsigned w=matrix93.w,h=matrix93.h;clearPhysical();for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){CRGB c=CRGB::Black;if(x==0||y==0||x==w-1||y==h-1)c=white;else if(x==w/2-1||y==h/2-1)c=gold;else if(x*h/w==y)c=blue;if(x<2&&y<2)c=red;else if(x>=w-2&&y<2)c=green;else if(x<2&&y>=h-2)c=blue;else if(x>=w-2&&y>=h-2)c=gold;physicalPx(x,y,c);}}
