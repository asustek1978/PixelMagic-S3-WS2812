#pragma once
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <cmath>
using std::max; using std::min;
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
inline void pinMode(int,int){} inline void digitalWrite(int,int){} inline int digitalRead(int){return HIGH;} inline uint32_t fakeMs=0; inline uint32_t millis(){return fakeMs;} inline void delay(int){} inline void delayMicroseconds(int){}
struct SerialType{void begin(int){} int available(){return 0;} char read(){return 0;} template<class... A>void printf(const char*,A...){} void println(const char*){}};
inline SerialType Serial;
#include <string>
#define PROGMEM
struct String:std::string {using std::string::string;using std::string::operator+=;String()=default;String(const std::string&s):std::string(s){}void remove(unsigned a,unsigned b){erase(a,b);}template<class T,typename std::enable_if<std::is_arithmetic<T>::value,int>::type=0>String(T n):std::string(std::to_string(n)){}template<class T,typename std::enable_if<std::is_integral<T>::value&&!std::is_same<T,char>::value,int>::type=0>String& operator+=(T n){append(std::to_string(n));return *this;}};
struct EspStub{uint32_t getFreeHeap(){return 170000;}uint32_t getHeapSize(){return 300000;}uint32_t getMinFreeHeap(){return 150000;}uint32_t getFreePsram(){return 8000000;}uint32_t getPsramSize(){return 8388608;}uint32_t getFlashChipSize(){return 16777216;}uint32_t getSketchSize(){return 1000000;}uint32_t getCpuFreqMHz(){return 240;}void restart(){}uint64_t getEfuseMac(){return 0x112233445566ULL;}};inline EspStub ESP;
inline void configTzTime(const char*,const char*,const char*,const char*){}

inline float mockTemperature=49.5f;inline float temperatureRead(){return mockTemperature;}
inline void* ps_malloc(size_t n){return malloc(n);}
