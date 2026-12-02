#include "Motor_Feather_V2.ino"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
using namespace Motion;
uint32_t virtual_time=0;
Link::Control frame{};
bool level(uint8_t p) { return (p<32 ? pinsLow : pinsHigh) & (1U<<(p%32)); }
void verifyTransition(uint32_t, uint32_t) {
  unsigned count=0;
  for (auto p : MOTOR_PWM) count+=level(p);
  assert(count <= 1);
  if (level(STBY)) assert(level(DIR1) && !level(DIR2));
}
void advance(unsigned ms,bool heartbeat=true) {
  while (ms--) {
    for (int k=0;k<8;++k) onTimer();
    ++virtual_time;
    if (heartbeat && virtual_time % 20==0) control(frame,virtual_time);
    loop();
  }
}
void send(uint8_t cmd,uint32_t id,uint8_t attempt=1,uint8_t wheel=1) {
  frame.command=cmd; frame.job=id; frame.qty=attempt; frame.wheel=wheel;
  control(frame,virtual_time); loop();
}
void goEdge(bool forward=true) {
  static const int negGray[4]={1,3,0,2}, posGray[4]={2,0,3,1};
  Encoder& e=local[0];
  unsigned ab=forward?negGray[e.last]:posGray[e.last];
  assert(CARTRIDGES[0].forwardSign==-1 && e.a>=32 && e.b>=32);
  GPIO.in1.val = ((ab>>1)<<(e.a-32)) | ((ab&1)<<(e.b-32));
  onEncoder(&e);
}
void finish(unsigned n) {
  assert(status.phase==ADVANCING && quantity==n && (n==1 || status.indexed==n-1));
  unsigned guard=0;
  while (forwardTravel(local[0].raw)<targetTravel) {
    goEdge(); if (++guard%100==0) loop();
    assert(guard<4000);
  }
  assert(reached && !level(STBY) && !duty);
  loop(); advance(STOP_SETTLE_MS+1);
  assert(status.phase==DONE && status.indexed==n && !level(STBY));
}
struct Stream {
  std::vector<uint8_t> bytes; size_t consumed=0;
  size_t write(const uint8_t*p,size_t n){bytes.insert(bytes.end(),p,p+n);return n;}
  int available(){return bytes.size()-consumed;} int read(){return bytes[consumed++];}
};
int main(int argc,char**argv){
  std::string s=argv[1]; begin(); frame.session=17; send(0,0);
  if(s=="oldpeer") {
    Stream io; Link::Control message{}; Link::send(io,frame); io.bytes[2]=Link::VERSION-1;
    auto crc=Link::crc(io.bytes.data()+2,sizeof(frame)+3);
    io.bytes[io.bytes.size()-2]=uint8_t(crc); io.bytes.back()=uint8_t(crc>>8);
    assert(!Link::receive(io,message)); return 0;
  }
  if(s=="powersupply") { send(Link::NUDGE,1,1,2); assert(status.fault==SETUP_REQUIRED&&!level(STBY)); return 0; }
  if(s=="badfirst") { send(Link::NUDGE,1,2); assert(status.fault==ABORTED&&!level(STBY)); return 0; }
  if(s=="bench" || s=="jog") {
    send(s=="bench"?1:Link::JOG,1);
    assert(targetTravel==lround((s=="bench"?60:15)*C1_COUNTS_PER_DEGREE));finish(1);return 0;
  }
  if(s.rfind("demo-",0)==0) {
    constexpr auto command=Link::DEMO_NUDGE;
    static_assert(Link::MAX_DEMO_ATTEMPTS==8 && Link::VERSION==14, "Recheck demo protocol and travel");
    if(s=="demo-time-wrap") virtual_time=UINT32_MAX-500;
    if(s=="demo-badfirst") {send(command,1,2);assert(status.fault==ABORTED&&!level(STBY));return 0;}
    if(s=="demo-disabled") {send(command,1,1,2);assert(status.fault==SETUP_REQUIRED&&!level(STBY));return 0;}
    send(command,1);const auto start=virtual_time;
    assert(demoTicksLeft==DEMO_TICKS && status.phase==ADVANCING);
    if(s=="demo-stall"){advance(NO_PROGRESS_MS+10);assert(status.fault==STALL&&!level(STBY));return 0;}
    if(s=="demo-stop"){goEdge();send(2,1);assert(status.phase==IDLE&&!configuredMask()&&!level(STBY));return 0;}
    if(s=="demo-link"){advance(130,false);assert(status.fault==LINK_LOST&&!level(STBY));return 0;}
    finish(1);
    if(s=="demo-switch"){send(Link::NUDGE,1,2);assert(status.phase==FAULT&&!level(STBY));return 0;}
    if(s=="demo-skipped"){send(command,1,3);assert(status.phase==FAULT&&!level(STBY));return 0;}
    if(s=="demo-replay"){send(0,1);send(command,1);assert(status.phase==IDLE&&!level(STBY));return 0;}
    if(s=="demo-park"||s=="demo-time-wrap"||s=="demo-timer-moving"||s=="demo-isr-cutoff") {
      if(s=="demo-timer-moving"||s=="demo-isr-cutoff") {
        advance(Link::DEMO_PIECE_TIMEOUT_MS-(virtual_time-start)-20);
        send(command,1,2);
        assert(status.phase==ADVANCING&&level(STBY)&&demoPieceStarted==start);
        if(s=="demo-isr-cutoff") {
          // Continue timer ticks alone; an output cutoff must occur before the UART lease expires.
          for(int i=0;i<20*8;++i) onTimer();
          assert(demoCutoff&&!level(STBY)&&!duty&&!expired);
          loop();
        } else advance(21);
        assert(status.fault==TIMED_OUT&&!level(STBY)&&!configuredMask());
      } else {
        advance(Link::DEMO_PIECE_TIMEOUT_MS-(virtual_time-start)+10);
        assert(status.phase==DONE&&!level(STBY)&&!status.fault&&demoTicksLeft==0);
        if(s=="demo-park"){
          send(0,1);assert(status.phase==IDLE&&!status.fault&&configuredMask());
        }else{
          send(command,1,2);assert(status.fault==TIMED_OUT&&!level(STBY));
        }
      }
      return 0;
    }
    assert(s=="demo-eight"||s=="demo-ninth"||s=="demo-next-piece"||s=="demo-coast");
    for(uint8_t n=2;n<=Link::MAX_DEMO_ATTEMPTS;++n) {
      send(command,1,n);
      assert(status.phase==DONE&&!level(STBY));
      advance(Link::NUDGE_WAIT_MS-25);assert(status.phase==DONE&&!level(STBY));
      advance(50);assert(status.phase==ADVANCING&&status.indexed==n-1);
      assert(demoPieceStarted==start);
      assert(targetTravel==lround(n*30*C1_COUNTS_PER_DEGREE));
      assert(pathLimit<=uint32_t(ceil(240*C1_COUNTS_PER_DEGREE)));
      assert(pathLimit<=pathCounts+uint32_t(ceil(32*C1_COUNTS_PER_DEGREE)));
      send(command,1,n-1);assert(status.phase==ADVANCING&&quantity==n);
      send(command,1,n);finish(n);send(command,1,n);
      assert(status.phase==DONE&&status.indexed==n&&!level(STBY));
      if(s=="demo-coast"&&n==5){
        for(int k=0;k<=tolerance+2;++k)goEdge();
        loop();assert(status.phase==FAULT&&status.fault==OVERRUN&&!level(STBY));return 0;
      }
    }
    if(s=="demo-ninth") {send(command,1,9);assert(status.phase==FAULT&&!level(STBY));}
    if(s=="demo-next-piece") {
      advance(Link::NUDGE_WAIT_MS+1);const auto pos=local[0].raw;
      send(command,2);assert(demoPieceStarted==virtual_time&&quantity==1&&origin==pos&&status.job==2);
      finish(1);
    }
    return 0;
  }
  if(s=="wrap"){virtual_time=UINT32_MAX-200;local[0].raw=50;}
  send(Link::NUDGE,1); assert(status.phase==ADVANCING && level(STBY));
  const uint32_t base=origin;
  if(s=="stall") {advance(NO_PROGRESS_MS+5);assert(status.fault==STALL&&!level(STBY)&&!configuredMask());return 0;}
  if(s=="loss") {advance(130,false);assert(status.fault==LINK_LOST&&!level(STBY)&&!configuredMask());return 0;}
  if(s=="stop") {goEdge();send(2,1);assert(status.phase==IDLE&&!configuredMask()&&!level(STBY));return 0;}
  if(s=="overshoot"){finish(1);for(int n=0;n<=tolerance+1;n++)goEdge();loop();assert(status.fault==OVERRUN&&!level(STBY));return 0;}
  if(s=="regress"){finish(1);for(int n=0;n<=tolerance+1;n++)goEdge(false);loop();assert(status.phase==FAULT&&!level(STBY));return 0;}
  if(s=="partial-second") {send(Link::NUDGE,1,2);assert(status.phase==FAULT&&!level(STBY));return 0;}
  finish(1);
  if(s=="replay-after-stop"){send(0,1);send(Link::NUDGE,1);assert(status.phase==IDLE&&!level(STBY));return 0;}
  if(s=="skip"){send(Link::NUDGE,1,3);assert(status.phase==FAULT&&!level(STBY));return 0;}
  if(s=="wrong-wheel"){send(Link::NUDGE,1,2,2);assert(status.phase==FAULT&&!level(STBY));return 0;}
  if(s=="skipjob"){send(Link::NUDGE,3);assert(status.phase==FAULT&&!level(STBY));return 0;}
  if(s=="repeated"){advance(4000);assert(status.phase==DONE&&!level(STBY)&&status.indexed==1);return 0;}
  assert(s=="four"||s=="wrap"||s=="fifth"||s=="late"||s=="fresh"||s=="coast");
  if(s=="coast"){for(int i=0;i<4;i++)goEdge();loop();}
  for(uint8_t n=2;n<=Link::maxAttempts(1);++n){
    uint32_t before=pathCounts;
    send(Link::NUDGE,1,n); // Expressing intent early cannot shorten the stopped dwell.
    assert(status.phase==DONE&&!level(STBY));
    advance(Link::NUDGE_WAIT_MS-35);assert(status.phase==DONE&&!level(STBY));
    advance(60);assert(status.phase==ADVANCING&&status.indexed==n-1&&level(STBY));
    assert(origin==base && pathCounts==before && targetTravel==lround(n*30*C1_COUNTS_PER_DEGREE));
    if(s=="late"){
      send(Link::NUDGE,1,n-1);assert(status.phase==ADVANCING&&quantity==n);
      send(Link::NUDGE,1,n);
    }
    finish(n);
    send(Link::NUDGE,1,n); assert(status.phase==DONE&&!level(STBY));
  }
  assert(pathCounts<=uint32_t(ceil(120*C1_COUNTS_PER_DEGREE)));
  if(s=="fifth"){send(Link::NUDGE,1,5);assert(status.phase==FAULT&&!level(STBY));return 0;}
  if(s=="fresh"){
    uint32_t old=local[0].raw; send(Link::NUDGE,2,1);
    advance(Link::NUDGE_WAIT_MS+30);
    assert(origin==old && status.job==2 && status.phase==ADVANCING && status.indexed==0);
    send(Link::NUDGE,1,4);assert(status.job==2 && status.phase==ADVANCING);
    send(Link::NUDGE,2,1);finish(1);
  }
}
