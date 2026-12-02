#pragma once
#include <cstdint>
struct Value { uint32_t val=0; };
uint32_t pinsLow=0,pinsHigh=0;
void verifyTransition(uint32_t previousLow,uint32_t previousHigh);
struct WritePort {
  uint32_t &pins;
  bool set;
  WritePort& operator=(uint32_t mask){
    uint32_t oldL=pinsLow,oldH=pinsHigh;
    if(set) pins |= mask; else pins &= ~mask;
    verifyTransition(oldL,oldH);
    return *this;
  }
};
struct WritePortHi {WritePort val;};
struct FakeGPIO {
  uint32_t in=0;
  Value in1;
  WritePort out_w1tc{pinsLow,false},out_w1ts{pinsLow,true};
  WritePortHi out1_w1tc{{pinsHigh,false}},out1_w1ts{{pinsHigh,true}};
} GPIO;
