#pragma once
#include <Adafruit_GFX.h>
#include <SPI.h>
#include <array>
#include <cassert>
class Adafruit_ILI9341 {
 public:
 static constexpr uint16_t color565(unsigned r,unsigned g,unsigned b){return (r>>3)<<11|(g>>2)<<5|(b>>3);}
 template<class... T> Adafruit_ILI9341(T...) {pixels.fill(0xdead);}
 void begin(uint32_t hz=0){frequency=hz;}
 void setRotation(uint8_t r){rotation=r;}
 void startWrite(){assert(!active);active=true;transactions++;}
 void endWrite(){assert(active);assert(written==capacity);active=false;}
 void setAddrWindow(uint16_t x,uint16_t y,uint16_t w,uint16_t h){
   assert(active&&w&&h&&x+w<=320&&y+h<=240);
   assert(written==capacity);
   windows++;x0=x;y0=y;ww=w;capacity=w*h;written=0;
 }
 void writePixels(uint16_t* data,uint32_t count,bool block=true,bool bigEndian=false){
   assert(active&&block&&!bigEndian);assert(written+count<=capacity);
   for(uint32_t i=0;i<count;++i){unsigned j=written+i;pixels[(y0+j/ww)*320+x0+j%ww]=data[i];}
   written+=count;writes+=count;
 }
 using Image=std::array<uint16_t,320*240>;
 Image pixels;
 size_t writes=0,windows=0,transactions=0;
 uint32_t frequency=0;uint8_t rotation=0;
 private:
 bool active=false;unsigned x0=0,y0=0,ww=1,capacity=0,written=0;
};
