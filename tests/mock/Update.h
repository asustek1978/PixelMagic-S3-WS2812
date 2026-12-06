#pragma once
#include <cstddef>
#include <cstdint>
#define U_FLASH 0
struct UpdateStub{bool canRollBack(){return true;}bool rollBack(){return true;}bool setMD5(const char*){return true;}bool running=false;size_t expected=0,received=0;int commits=0,aborts=0;bool endOK=true;bool begin(size_t n,int){running=true;expected=n;received=0;return true;}bool isRunning(){return running;}void abort(){running=false;aborts++;}size_t write(uint8_t*,size_t n){received+=n;return n;}bool end(bool){if(!running||received!=expected||!endOK)return false;running=false;commits++;return true;}};inline UpdateStub Update;
