#pragma once
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
using std::min; using std::max;
template<class T> T constrain(T n,T lo,T hi){return std::max(lo,std::min(n,hi));}
#define LOW 0
#define HIGH 1
#define INPUT_PULLUP 2
inline uint32_t testMillis=1000;
inline uint32_t testSubMsUs=0; // 0..999; lets simulated GPIO edges fall between loop() calls
inline int testKnob=0;
inline std::map<int,int> testPins;
inline int analogRead(int){return testKnob;}
inline int digitalRead(int pin){return testPins.count(pin)?testPins[pin]:1;}
inline uint32_t millis(){return testMillis;}
inline void delay(uint32_t n){testMillis+=n;}
inline void pinMode(int,int){}
struct FakeSerial {
  std::string log;
  int txSpace = 128; // Supplied by each test; no host UART is opened.
  void begin(unsigned long) {}
  template<class... A> void begin(unsigned long,A...) {}
  int availableForWrite() const { return txSpace; }
  void println(const char* t) { log += t; log += '\n'; }
  template<class... T> void printf(const char* f,T... v) {
    char b[512]; std::snprintf(b,sizeof b,f,v...); log += b;
  }
  void print(const char* t) { log += t; }
  void println() { log += '\n'; }
  int available() { return 0; }
  int read() { return -1; }
  size_t write(const uint8_t* p, size_t n) { log.append(reinterpret_cast<const char*>(p),n); return n; }
};
inline FakeSerial Serial,Serial2;

#define PROGMEM
using String = std::string;
class __FlashStringHelper;
using boolean = bool;
inline void yield(){}
inline float radians(float d){return d*0.01745329251994329577f;}

#define INPUT 0
#define OUTPUT 1
#define CHANGE 4
#define SERIAL_8N1 0
#define DRAM_ATTR
#define ARDUINO_ISR_ATTR
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x)
#define portEXIT_CRITICAL(x)
#define portENTER_CRITICAL_ISR(x)
#define portEXIT_CRITICAL_ISR(x)
using portMUX_TYPE=int;
inline void attachInterruptArg(int, void(*)(void*),void*,int){}
inline void digitalWrite(int,int){}
inline void delayMicroseconds(int){}
#define pdTRUE 1
#define pdPASS 1
#define pdMS_TO_TICKS(x) x
inline void vTaskDelay(uint32_t){}
template<class... A> int xTaskCreatePinnedToCore(A...){return 1;}
#include <deque>
struct FakeQueue{size_t width;std::deque<std::vector<uint8_t>> data;};
using QueueHandle_t=FakeQueue*;
inline FakeQueue queueForSim;
inline QueueHandle_t xQueueCreate(size_t,size_t width){queueForSim.width=width;queueForSim.data.clear();return &queueForSim;}
inline int xQueueSend(QueueHandle_t q,const void* val,int){auto p=(const uint8_t*)val;q->data.emplace_back(p,p+q->width);return 1;}
inline int xQueueReceive(QueueHandle_t q,void* val,int){if(q->data.empty())return 0;memcpy(val,q->data.front().data(),q->width);q->data.pop_front();return 1;}
inline uint32_t micros(){return uint32_t(testMillis*1000U + testSubMsUs);}
inline int digitalPinToInterrupt(int n){return n;}
inline void (*beamPinISR)();
inline void attachInterrupt(int p,void(*f)(),int){if(p==21)beamPinISR=f;}
