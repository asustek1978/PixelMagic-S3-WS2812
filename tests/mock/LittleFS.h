#pragma once
#include <map>
#include <vector>
#include <cstring>
#include "Arduino.h"
struct File{std::vector<uint8_t>* data=nullptr;size_t pos=0;File()=default;File(std::vector<uint8_t>*d):data(d){}explicit operator bool()const{return data;}size_t size(){return data?data->size():0;}size_t read(uint8_t*p,size_t n){if(!data)return 0;n=std::min(n,data->size()-pos);memcpy(p,data->data()+pos,n);pos+=n;return n;}size_t write(const uint8_t*p,size_t n){if(!data)return 0;data->insert(data->end(),p,p+n);return n;}void close(){}void flush(){}};
struct MockLittleFS{bool mounted=false;std::map<std::string,std::vector<uint8_t>> files;bool begin(bool format=false){if(format)mounted=true;return mounted;}bool exists(const String&p){return files.count(p);}bool remove(const String&p){return files.erase(p)>0;}bool rename(const String&a,const String&b){if(!exists(a)||exists(b))return false;files[b]=std::move(files[a]);files.erase(a);return true;}File open(const String&p,const char*m){if(!mounted)return {};if(*m=='w'){files[p].clear();return File(&files[p]);}return exists(p)?File(&files[p]):File();}};
inline MockLittleFS LittleFS;
