#pragma once
#include "Arduino.h"
struct Preferences {
 inline static std::map<std::string,std::vector<uint8_t>> values; inline static std::string failingKey;
 bool begin(const char*, bool=false){return true;}
 size_t getBytesLength(const char*k){return values.count(k)?values[k].size():0;}
 size_t getBytes(const char*k,void*d,size_t n){n=std::min(n,getBytesLength(k));if(n)memcpy(d,values[k].data(),n);return n;}
 size_t putBytes(const char*k,const void*d,size_t n){if(k==failingKey)return 0;auto a=(const uint8_t*)d;values[k]={a,a+n};return n;}
 bool getBool(const char*k,bool d=false){getBytes(k,&d,sizeof d);return d;}size_t putBool(const char*k,bool d){return putBytes(k,&d,sizeof d);}
 uint8_t getUChar(const char*k,uint8_t d=0){getBytes(k,&d,sizeof d);return d;}size_t putUChar(const char*k,uint8_t d){return putBytes(k,&d,sizeof d);}
 uint64_t getULong64(const char*k,uint64_t d=0){getBytes(k,&d,sizeof d);return d;}size_t putULong64(const char*k,uint64_t d){return putBytes(k,&d,sizeof d);}
};
