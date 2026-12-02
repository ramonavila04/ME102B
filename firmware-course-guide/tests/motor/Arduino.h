#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
using std::size_t;
#define LOW 0
#define HIGH 1
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define SERIAL_8N1 0
#define CHANGE 3
#define IRAM_ATTR
#define DRAM_ATTR
#define ARDUINO_ISR_ATTR
using portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL_ISR(x) ((void)0)
#define portEXIT_CRITICAL_ISR(x) ((void)0)
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
struct hw_timer_t {};
extern uint32_t virtual_time;
inline uint32_t millis(){return virtual_time;}
void digitalWrite(uint8_t,int){} void pinMode(uint8_t,int){} void attachInterrupt(uint8_t,void(*)(),int){}
void attachInterruptArg(uint8_t,void(*)(void*),void*,int){}
hw_timer_t *timerBegin(int){static hw_timer_t t;return &t;}
void timerAttachInterrupt(hw_timer_t*,void(*)()){} void timerAlarm(hw_timer_t*,int,bool,int){}
struct SerialMock { void begin(int,int=0,int=0,int=0){} int available(){return 0;} int read(){return -1;} size_t write(const uint8_t*,size_t n){return n;} template<class... T> void printf(const char*,T...){} } Serial,Serial2;
