#include <cassert>
#include <cstdio>
#include <iostream>
#include <vector>
#include "Display_HUZZAH32.ino"
#include "DispenseCycle.ino"
#include "Calibration.ino"
#include "Hardware.cpp"
#include "Beam.cpp"
gpio GPIO{};
int64_t esp_timer_get_time(){return int64_t(testMillis)*1000;}
namespace sim {
const int32_t origin=-450000;
float offsetGrams=0, swingGrams=0, driftPerSecond=0; unsigned int count=0;
uint32_t nextTime=0;
bool sampling=true, linked=true;
struct Motion {uint32_t at,job; uint8_t ordinal,wheel,command;};
std::vector<Motion> sent;
Link::Control last{};
void advance(uint32_t dt) {
    auto end=millis()+dt;
    while(millis()!=end) {
        if(linked) HW::heardAt=millis();
        if(sampling && int32_t(millis()-nextTime)>=0){
            ++count;
            offsetGrams+=driftPerSecond*.1f;
            HW::Reading r{int32_t(origin+HW::cfg.countsPerGram*(offsetGrams+(count%2?1:-1)*swingGrams)),millis(),count};
            xQueueSend(HW::sampleQueue,&r,0);nextTime=millis()+100;
        }
        loop();
        auto cmd=HW::request;
        if(cmd.command!=last.command || cmd.wheel!=last.wheel || cmd.qty!=last.qty || cmd.job!=last.job) {
            if(cmd.command!=0)sent.push_back({millis()-1,cmd.job,cmd.qty,cmd.wheel,cmd.command});
            last=cmd;
        }
    }
}
void phase(uint8_t p,uint8_t i,uint8_t f=0){
    HW::remote={HW::request.session,HW::request.job,p,i,f,1,0};
    HW::heardAt=millis();
    HW::refreshLink();
}
void initialize(uint32_t start=10000){
    testMillis=start;
    storageReady=true; sampling=false;
    GPIO.in=1UL<<Beam::PIN; Beam::begin();
    HW::sampleQueue=xQueueCreate(96,sizeof(HW::Reading));
    HW::haveTask=HW::havePeer=true;
    HW::request.session=11;
    HW::cfg.countsPerGram=7969.63;HW::cfg.margin=0;HW::tared=false;
    nextTime=millis();phase(0,0);
    openCalibration();advance(2300);
}
}
static void command(const std::string &cmd) {
    char data[88]; snprintf(data,sizeof(data),"%s",cmd.c_str()); HW::serviceCommand(data);
}
static void check(bool x,int line) {
    if(x)return;
    std::cerr<<"failed at line "<<line<<" state="<<int(state)<<" action="<<int(benchAction)<<" mv="<<sim::sent.size()<<" motorJob="<<HW::request.job<<" motorCommand="<<int(HW::request.command)<<" log:\n"<<Serial.log<<"\n";exit(1);
}
#define expect(expr) check((expr),__LINE__)
namespace sim {
void opticalEdge(bool blocked){GPIO.in=uint32_t(!blocked)<<Beam::PIN;beamPinISR();}
void pass(int ms=10){opticalEdge(true);advance(ms);opticalEdge(false);advance(7);}
void tapSelect(){testPins[PIN_SELECT]=LOW;advance(43);testPins[PIN_SELECT]=HIGH;advance(45);}
void startProof(){command("BEAM");advance(5);}
void prove(){startProof(); pass(15);advance(1100);}
void request(int n=1){command(std::string("BEAM ")+std::to_string(n));advance(1);}
void startMove(int n=1){request(n);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1&&HW::request.command==Link::NUDGE&&HW::currentPiece==1);phase(1,0);advance(50);}
void stopMove(){phase(3,1);advance(1);expect(state==ST_CHECKING);}
void isAlarm(){expect(state==ST_ALARM);expect(HW::request.command==0);expect(sent.size()==1);}
}
int main(int argc,char**argv){
  using namespace sim;
  const std::string c=argc>1?argv[1]:"one";
  initialize(c=="us-wrap"?4290520:10000); // micros wraps through the cycle in wrap case
  if(c=="passive"){command("STATUS"); advance(60);expect(sent.empty()&&!beamProven());pass();command("STATUS"); expect(!beamProven()&&sent.empty());return 0;}
  if(c=="no-proof"){request();tapSelect();expect(sent.empty()&&!beamProven());return 0;}
  if(c=="proof-blocked"){opticalEdge(true);advance(100);startProof();advance(400);expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-glitch"){startProof();opticalEdge(true);opticalEdge(false);advance(10);expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-timeout"){startProof();advance(70000);pass();expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-stop"){startProof();command("STOP");advance(10);pass();expect(!beamProven()&&sent.empty());return 0;}
  prove();expect(beamProven()&&sent.empty());expect(!HW::scaleReady());
  if(c=="proof")return 0;
  if(c=="bad-input"){for(const char* txt:{"BEAM 0","BEAM 7","BEAM 01","BEAM 2x","BEAM 1 2","DELTA 0","DELTA 2x"}){
    command(txt);advance(2);expect(sent.empty()&&!calibrationDose);}return 0;}
  if(c=="dispense-alias"||c=="delta-alias"){
    command(c=="dispense-alias"?"DISPENSE":"DELTA 1");advance(1);expect(state==ST_BOWL_READY&&sent.empty());
    tapSelect();expect(sent.size()==1&&HW::request.command==Link::NUDGE);return 0;}
  if(c=="proof-pause"){command("BEAM");command("STEP");advance(1);expect(sent.empty()&&!beamProven());return 0;}
  if(c=="bowl-expired"){request();expect(state==ST_BOWL_READY);advance(120030);expect(state==ST_ALARM&&sent.empty());return 0;}
  if(c=="held-before-bowl"){testPins[PIN_SELECT]=LOW;advance(70);request();expect(state==ST_BOWL_READY&&sent.empty());
    testPins[PIN_SELECT]=HIGH;advance(80);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1);return 0;}
  if(c=="storage-fail"){Preferences::failingKey="pending";request();tapSelect();expect(sent.empty()&&!storageReady);return 0;}
  if(c=="normal-preflight-no-scale"){
    inCalibration=false; doseCount=1; doses[0]={EVERY_DAY,7,0,1,1};
    startDispense(1,1);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1);return 0;}
  if(c=="six"){
    startMove(6);
    for(int i=1;i<=6;i++){
      if(i>1){phase(1,0);advance(20);}pass();stopMove();advance(2050);
      expect(state==ST_REVIEW&&detectedDrops==i&&sent.size()==size_t(i));
      tapSelect();if(i<6)expect(sent.size()==size_t(i+1)&&HW::currentPiece==i+1);
    }expect(state==ST_WAITING);tapSelect();expect(!pendingInspection);return 0;}

  if(c=="before-arm"){pass();startMove();stopMove();advance(6000);expect(detectedDrops==0);isAlarm();return 0;}
  if(c=="no-link"){linked=false;advance(1000);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="inspection"){pendingInspection=true;request();tapSelect();expect(sent.empty());return 0;}
  if(c=="held-back"){testPins[PIN_BACK]=LOW;request();advance(30);tapSelect();expect(sent.empty());return 0;}
  if(c=="blocked-before"){opticalEdge(true);advance(25);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="unconfigured"){HW::remote.configuredMask=0;advance(1);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="before-select"){request();expect(state==ST_BOWL_READY);pass();tapSelect();expect(sent.empty());return 0;}
  if(c=="cancel-prompt"){request();expect(state==ST_BOWL_READY);command("STOP");advance(3);tapSelect();expect(sent.empty());return 0;}
  if(c=="back-prompt"){request();testPins[PIN_BACK]=LOW;advance(2);testPins[PIN_BACK]=HIGH;advance(60);tapSelect();expect(sent.empty());return 0;}
  bool multi=c=="two";
  startMove(multi?2:1);
  if(c=="lost"){linked=false;advance(1000);isAlarm();return 0;}
  if(c=="jam"){phase(4,0,1);advance(1);isAlarm();return 0;}
  if(c=="stale"){phase(3,1);--HW::remote.job;advance(1500);isAlarm();return 0;}
  if(c=="stop-moving"){command("STOP");advance(10);isAlarm();return 0;}
  if(c=="back-moving"){testPins[PIN_BACK]=LOW;advance(2);isAlarm();return 0;}
  if(c=="stuck"){opticalEdge(true);advance(360);isAlarm();return 0;}
  if(c=="glitch"){opticalEdge(true);opticalEdge(false);advance(10);isAlarm();return 0;}
  if(c=="extra-during"){pass();pass();advance(1);isAlarm();return 0;}
  if(c=="one"||c=="us-wrap"||c=="extra-check"||c=="extra-review"||c=="extra-pickup"||c=="two"||c=="late-review-block")pass();
  stopMove();
  if(c=="abort-wait"){command("STOP");advance(20);isAlarm();return 0;}
  if(c=="lost-wait"){linked=false;advance(400);isAlarm();return 0;}
  if(c=="no-drop"){advance(6500);isAlarm();expect(detectedDrops==0);return 0;}
  if(c=="restore-at-deadline"||c=="restore-before"||c=="restore-just-late"){
    uint32_t from=(micros()-opticalDoneUs)/1000U;advance(1980-from);
    opticalEdge(true);advance(c=="restore-just-late"?21:c=="restore-before"?19:20);
    opticalEdge(false);advance(12);
    if(c=="restore-just-late"){isAlarm();expect(detectedDrops==0);}else expect(state==ST_REVIEW&&detectedDrops==1);return 0;}
  if(c=="late-pending"){advance(1999);opticalEdge(true);advance(7);isAlarm();return 0;}
  if(c=="fw-version"){++HW::remote.session;advance(801);isAlarm();return 0;}
  if(c=="after-deadline"){uint32_t t=millis();testMillis=t+2300;opticalEdge(true);testMillis+=25;opticalEdge(false);testMillis+=7;advance(2);isAlarm();return 0;}
  if(c=="dwell"){advance(300);pass();}
  if(c=="extra-check"){advance(300);pass();advance(1);isAlarm();return 0;}
  advance(2300);expect(state==ST_REVIEW&&detectedDrops==1&&sent.size()==1);
  if(c=="extra-review"){pass();advance(1);isAlarm();return 0;}
  if(c=="late-review-block"){opticalEdge(true);advance(2);tapSelect();expect(state!=ST_WAITING);return 0;}
  if(multi){
    advance(1000);expect(state==ST_REVIEW&&sent.size()==1);tapSelect();expect(sent.size()==2&&!countConfirmed);expect(HW::currentPiece==2&&HW::request.qty==1);
    phase(1,0);advance(50);pass();stopMove();advance(2300);expect(state==ST_REVIEW&&detectedDrops==2);
  }
  tapSelect();expect(state==ST_WAITING&&countConfirmed&&pendingInspection);
  if(c=="extra-pickup"){pass();advance(1);isAlarm();return 0;}
  advance(1500);expect(state==ST_WAITING&&pendingInspection);
  tapSelect();expect(!pendingInspection&&HW::request.command==0);
}
