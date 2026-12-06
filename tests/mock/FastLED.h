#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
struct CHSV{uint8_t h,s,v; CHSV(int a,int b,int c):h(a),s(b),v(c){}};
struct CRGB{uint8_t r=0,g=0,b=0;CRGB()=default;CRGB(int a,int z,int c):r(a),g(z),b(c){} CRGB(CHSV c){float h=c.h*6.f/256,s=c.s/255.f,v=c.v/255.f;int i=int(h);float f=h-i,p=v*(1-s),q=v*(1-s*f),t=v*(1-s*(1-f));float a[6][3]={{v,t,p},{q,v,p},{p,v,t},{p,q,v},{t,p,v},{v,p,q}};r=a[i][0]*255;g=a[i][1]*255;b=a[i][2]*255;} void nscale8_video(uint8_t v){auto f=[&](uint8_t x){return x&&v?uint8_t((uint16_t(x)*v>>8)+1):0;};r=f(r);g=f(g);b=f(b);} static const CRGB Black;};
inline const CRGB CRGB::Black(0,0,0);
inline CRGB HeatColor(uint8_t t){return CRGB(std::min(255,int(t)*3),std::clamp(int(t)*3-255,0,255),std::clamp(int(t)*3-510,0,255));}
inline void fill_solid(CRGB* p,int n,CRGB c){std::fill(p,p+n,c);}
struct WS2812B{};enum EOrder{GRB};
struct FastLEDType{template<class T,int P,EOrder O>void addLeds(CRGB*,int){}void setMaxPowerInVoltsAndMilliamps(int,int){}void setDither(int){}void setBrightness(int){}void clear(bool){}void show(){}};
inline FastLEDType FastLED;
