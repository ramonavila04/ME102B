#pragma once
struct SPIClass {
 int sck=-3,miso=-3,mosi=-3,ss=-3;
 void begin(int32_t c=-1,int32_t i=-1,int32_t o=-1,int32_t s=-1){sck=c;miso=i;mosi=o;ss=s;}
};
inline SPIClass SPI;
