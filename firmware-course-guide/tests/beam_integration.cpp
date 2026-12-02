#include <cassert>
#include <cstdio>
#include <iostream>
#include <vector>
#include "Display_HUZZAH32.ino"
// Spy only on scale-dependent decisions in the actual dose state machine.
// Raw HX sampling, STATUS and Calibration diagnostics elsewhere keep running.
// Each wrapper forwards to the real function, so the scale-enabled regressions
// still execute the production checks with their simulated sample stream.
namespace HW {
static unsigned testScaleDecisions=0;
static bool spyWeightMargin(float& g){++testScaleDecisions;return weightMargin(g);}
static bool spyStable(float& g){++testScaleDecisions;return stableWeight(g);}
static bool spyBaseline(WeightWindow& w){++testScaleDecisions;return captureBowlBaseline(w);}
static bool spyGain(const WeightWindow& w,uint32_t t,float& g){++testScaleDecisions;return bowlGainConfirmed(w,t,g);}
static bool spyReturn(const WeightWindow& w,uint32_t t,float g){++testScaleDecisions;return bowlReturnedToBaseline(w,t,g);}
}
#define weightMargin spyWeightMargin
#define stableWeight spyStable
#define captureBowlBaseline spyBaseline
#define bowlGainConfirmed spyGain
#define bowlReturnedToBaseline spyReturn
#include "DispenseCycle.ino"
#undef weightMargin
#undef stableWeight
#undef captureBowlBaseline
#undef bowlGainConfirmed
#undef bowlReturnedToBaseline
#include "Calibration.ino"
#include "Hardware.cpp"
#include "Beam.cpp"
gpio GPIO{};
// The ESP32 timer is 64 bit and monotonic even when Arduino millis() wraps.
int64_t esp_timer_get_time(){
    static uint32_t previous=0;
    static int64_t epochMs=0;
    if(testMillis<previous) epochMs+=INT64_C(1)<<32;
    previous=testMillis;
    return (epochMs+int64_t(testMillis))*1000 + testSubMsUs;
}
namespace sim {
const int32_t origin=-450000;
float offsetGrams=0, swingGrams=0, driftPerSecond=0; unsigned int count=0;
uint32_t nextTime=0;
bool sampling=true, linked=true;
bool clockConnected=false;
uint32_t clockStartMs=0, clockStartEpoch=0;
struct Motion {uint32_t at,job; uint8_t ordinal,wheel,command;};
std::vector<Motion> sent;
Link::Control last{};
uint8_t configuredMask=1;
void advance(uint32_t dt) {
    auto end=millis()+dt;
    while(millis()!=end) {
        if(linked) HW::heardAt=millis();
        // Emulate a valid DS3231 cache at the input boundary. The application
        // still reads the clock, evaluates the schedule, and persists each attempt.
        if(clockConnected) {
            HW::rtcValid=true;
            HW::rtcEpoch=clockStartEpoch+(millis()-clockStartMs)/1000U;
            HW::rtcAt=HW::rtcLastPoll=millis();
        }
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
    HW::remote={HW::request.session,HW::request.job,p,i,f,configuredMask,0};
    HW::heardAt=millis();
    HW::refreshLink();
}
void initialize(uint32_t start=10000){
    testMillis=start; testSubMsUs=0;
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
    std::cerr<<"failed at line "<<line<<" state="<<int(state)<<" action="<<int(benchAction)<<" mv="<<sim::sent.size()<<" motorJob="<<HW::request.job<<" motorCommand="<<int(HW::request.command)<<" log:\n"<<Serial.log.substr(Serial.log.size()>2000?Serial.log.size()-2000:0)<<"\n";exit(1);
}
#define expect(expr) check((expr),__LINE__)
namespace sim {
void opticalEdge(bool blocked){GPIO.in=uint32_t(!blocked)<<Beam::PIN;beamPinISR();}
void pass(int ms=10){opticalEdge(true);advance(ms);opticalEdge(false);advance(7);}
void tapSelect(){testPins[PIN_SELECT]=LOW;advance(43);testPins[PIN_SELECT]=HIGH;advance(45);}
// Set the ADC to the center of a physical knob selection band. Leave the
// real potentiometer averaging, hysteresis, UI refresh and button debounce active.
void pointCalibrationKnob(int choice){
    testKnob=((2*choice+1)*4096)/(2*7);
    advance(450);
    expect(inCalibration && benchChoice==choice && sent.empty() && HW::request.command==0);
}
void startProof(){command("BEAM");advance(5);}
void prove(){startProof(); pass(15);advance(1100);}
void request(int n=1){command(std::string("BEAM ")+std::to_string(n));advance(1);}
void startMove(int n=1){request(n);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1&&HW::request.command==Link::DEMO_NUDGE&&HW::currentPiece==1);phase(1,0);advance(50);}
void stopMove(){phase(3,1);advance(1);expect(state==ST_CHECKING);}
void isAlarm(){expect(state==ST_ALARM);expect(HW::request.command==0);expect(sent.size()==1);}
// Mock the inputs of a previously tared, calibrated, stable scale. The product's
// actual sample ring, freshness, continuity and stability checks are exercised.
void installScale(float initialGrams=0) {
    HW::cfg.countsPerGram=7969.63f; HW::cfg.margin=0.05f; HW::tared=true;
    HW::zero=origin; HW::emptySpan=2;
    sampling=true; offsetGrams=initialGrams; swingGrams=0; driftPerSecond=0;
    nextTime=millis(); advance(1500);
    expect(HW::scaleReady());
}
void scheduleDue(uint8_t qty, bool secondWheel=false) {
    // Pick a plausible local wall clock one second before a minute boundary.
    clockStartEpoch=1764604799U; clockStartMs=millis(); clockConnected=true;
    time_t due=clockStartEpoch+1; struct tm t{}; gmtime_r(&due,&t);
    doseCount=1; doses[0]={EVERY_DAY,uint8_t(t.tm_hour),uint8_t(t.tm_min),qty,1};
    if(secondWheel){doses[1]=doses[0];doses[1].wheel=2;doseCount=2;}
    inCalibration=false; enterIdle();
    advance(1000); expect(sent.empty());
}
void checkMotion(unsigned count) {
    expect(sent.size()==count);
    for(unsigned i=0;i<count;i++) {
        expect(Link::isOptical(sent[i].command) && sent[i].ordinal==1 && sent[i].wheel==1);
        expect(Link::forwardTargetDegrees(sent[i].wheel,sent[i].ordinal)==30 && Link::STEP_DEGREES==60);
        expect(sent[i].job!=0);
        if(i)expect(sent[i].job>sent[i-1].job);
    }
}
// An issued UART request repeats in normal operation. A physical index is
// uniquely addressed by (job, ordinal), even when its acknowledgement is late.
void expectOpticalRequest(size_t total, unsigned piece, unsigned attempt, bool demo=true) {
    expect(sent.size()==total && attempt>=1 && attempt<=(demo?8U:1U));
    const auto &m=sent.back();
    expect(m.job && m.wheel==1 && m.command==(demo?Link::DEMO_NUDGE:Link::NUDGE) && m.ordinal==attempt);
    expect(Link::DISPENSE_STEP_DEGREES==30 && Link::MAX_DEMO_ATTEMPTS==8);
    expect(Link::maxAttempts(m.wheel)==4 && Link::forwardTargetDegrees(m.wheel,5)==0);
    expect(HW::currentPiece==piece && detectedDrops==piece-1);
    for(size_t i=0;i+1<sent.size();++i)expect(sent[i].job!=m.job || sent[i].ordinal!=m.ordinal);
    if(total>1)expect(attempt==1 ? m.job>sent[total-2].job : m.job==sent[total-2].job);
    expect(state==ST_DISPENSING);
}
void settleOptical(unsigned attempt) {
    phase(1,attempt-1);advance(35);
    phase(3,attempt);advance(1);expect(state==ST_CHECKING);
}
// Time from a reported settled wheel; the next index must also survive the
// 150 ms late-drop guard and another check of the actual beam signal.
void cleanMiss(unsigned currentCount){
    expect(sent.size()==currentCount);
    advance(1999);expect(sent.size()==currentCount);
    advance(145);expect(sent.size()==currentCount);
    advance(40);
}
// Exercise every move and its complete observation interval. An eighth clean
// miss raises an inspection alarm and cannot allocate a new (ninth) motor job.
void eightMisses(bool firstAlreadySettled=false) {
    for(unsigned i=1;i<=8;++i) {
        if(!firstAlreadySettled || i!=1) {
            expectOpticalRequest(i,1,i);settleOptical(i);
        }
        if(i<8) cleanMiss(i);
        else {
            advance(1999); expect(state==ST_CHECKING && sent.size()==8 && !detectedDrops);
            advance(400); expect(state==ST_ALARM && !HW::request.command && pendingInspection);
            expect(std::string(alarmMsg)=="NO DROP / CHECK PATH");
        }
    }
    const uint32_t job=sent.back().job;
    pass();phase(3,8);advance(2500);
    expect(sent.size()==8 && sent.back().job==job && !HW::request.command && !detectedDrops);
}
void chooseRootRow(const char *label){
    int row=-1;expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN);
    for(int i=0;i<listCount;++i)if(!strcmp(listBuf[i],label)){expect(row<0);row=i;}
    expect(row>=0);testKnob=((2*row+1)*4096)/(2*listCount);advance(100);
    expect(sel==row);tapSelect();
}
void enableInertDemoFromPanel(){
    pointCalibrationKnob(6);tapSelect();chooseRootRow("Inert demo retries");
    const int pick=!strcmp(listBuf[0],"Enable for inert pieces")?0:1;
    expect(!strcmp(listBuf[pick],"Enable for inert pieces"));
    testKnob=((2*pick+1)*4096)/(2*listCount);advance(100);tapSelect();advance(100);
    expect(inertDemoRetries && !inCalibration && sent.empty());
}
}
// Exercise the real beam ISR without running loop() between the edges. This
// also covers cases where a screen redraw spans an entire passage.
static void elapseUs(uint32_t us) {
  const uint64_t elapsed = uint64_t(testSubMsUs) + us;
  testMillis += uint32_t(elapsed / 1000);
  testSubMsUs = uint32_t(elapsed % 1000);
}
static void pulseUs(uint32_t widthUs) {
  sim::opticalEdge(true); elapseUs(widthUs); sim::opticalEdge(false);
}
static void pulseBetweenLoops(uint32_t widthMs) {
  pulseUs(widthMs * 1000U); elapseUs(7000); // let the clear interval settle
}
static size_t liveLineCount() {
  const std::string prefix = "BEAM LIVE ";
  size_t n = 0, at = 0;
  while ((at = Serial.log.find(prefix,at)) != std::string::npos) { ++n; at += prefix.size(); }
  return n;
}
// Start timing immediately after one passive report, independent of boot phase.
static void syncLiveReport() {
  Serial.log.clear();
  for(unsigned i=0; i<100 && !liveLineCount(); ++i) sim::advance(1);
  expect(liveLineCount()==1);
  Serial.log.clear();
}
static void expectLive(const char* stateText,unsigned passages,unsigned added,unsigned glitches,unsigned rejected) {
  char line[120];
  std::snprintf(line,sizeof line,"BEAM LIVE %s | passages=%u (+%u) | glitches=%u (+%u)\n",
                stateText,passages,added,glitches,rejected);
  expect(Serial.log.find(line)!=std::string::npos);
}
// Navigate using the actual knob and button. The clock and physical beam remain
// simulated; at the due minute the scheduler itself must produce each motion.
static void knobTap(int index, int choices) {
  using namespace sim;
  expect(index>=0 && index<choices);
  testKnob=((2*index+1)*4096)/(2*choices);advance(100);
  expect(sel==index);tapSelect();
}
static void armDemoFromMenu(bool tapUnchanged=false) {
  using namespace sim;
  if (state==ST_IDLE) tapSelect();
  expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN);
  chooseRootRow("Arm empty bowl");expect(screen==SCR_ARM_BOWL && sent.empty());
  expect(!strcmp(listBuf[sel],"Cancel")); // a stationary knob's second click is harmless
  if(tapUnchanged) tapSelect();
  else {
    for(int i=0;i<listCount;++i) if(!strcmp(listBuf[i],"Bowl empty - arm")){knobTap(i,listCount);return;}
    expect(false);
  }
}
static void savePanelSchedule() {
  using namespace sim;
  chooseRootRow("Add a dose");
  expect(screen==SCR_WHEEL);knobTap(0,pickN);
  expect(screen==SCR_DAYS);knobTap(4,listCount); // Monday only
  expect(screen==SCR_DAYS);knobTap(0,listCount); // Done
  expect(screen==SCR_HOUR);knobTap(16,pickN);
  expect(screen==SCR_MINUTE);knobTap(0,pickN);
  expect(screen==SCR_QTY);knobTap(1,pickN);
  expect(screen==SCR_CONFIRM);knobTap(0,listCount);
  advance(1600);
  expect(state==ST_SETTINGS && screen==SCR_ARM_BOWL && !strcmp(listBuf[sel],"Cancel"));
  expect(!scheduledBowlMatches(Beam::snapshot()) && sent.empty());
  const int arm=strcmp(listBuf[0],"Bowl empty - arm")==0?0:1;
  expect(!strcmp(listBuf[arm],"Bowl empty - arm"));knobTap(arm,listCount);
  expect(state==ST_IDLE && scheduledBowlMatches(Beam::snapshot()) && doseCount==1 &&
         doses[0].wheel==1 && doses[0].qty==2 &&
         doses[0].days==1 && doses[0].hour==16 && doses[0].minute==0);
}
// The deployed bench profile. Configure via real knob/button services and drive
// the RTC input across a due minute. No hidden demo toggle, tare or bowl arm.
static void enterPrototypeMenu(bool proof=true) {
  using namespace sim;
  if(proof){prove();expect(beamProven());}
  pointCalibrationKnob(6);tapSelect();
  expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN && sent.empty());
  for(int i=0;i<listCount;++i)expect(strcmp(listBuf[i],"Arm empty bowl") && strcmp(listBuf[i],"Inert demo retries"));
  HW::testScaleDecisions=0;
}
static void storeDoseWithKnob(int day,int hour,int minute,int wheel,int qty) {
  using namespace sim;
  const int row=doseCount;
  chooseRootRow("Add a dose");
  expect(screen==SCR_WHEEL);knobTap(wheel-1,pickN);
  expect(screen==SCR_DAYS);knobTap(4+day,listCount);knobTap(0,listCount);
  expect(screen==SCR_HOUR);knobTap(hour,pickN);
  expect(screen==SCR_MINUTE);knobTap(minute,pickN);
  expect(screen==SCR_QTY);knobTap(qty-1,pickN);
  expect(screen==SCR_CONFIRM);knobTap(0,listCount);
  expect(doseCount==row+1 && doses[row].wheel==wheel && doses[row].qty==qty &&
         doses[row].days==(1<<day) && doses[row].hour==hour && doses[row].minute==minute);
  expect(!scheduledBowlMatches(Beam::snapshot()) && sent.empty() && !HW::testScaleDecisions);
}
static void setRTCBeforeDue(uint32_t epoch) {
  using namespace sim;
  clockStartEpoch=epoch-1;clockStartMs=millis();clockConnected=true;
  advance(1000);expect(sent.empty());
}
static void verifyPrototypeFlow(const std::string &c){
  using namespace sim;
  if(c.rfind("proto-group-",0)==0) {
    enterPrototypeMenu();configuredMask=5;phase(0,0);
    storeDoseWithKnob(0,7,0,1,2);advance(1800);tapSelect(); // Clock > Menu
    storeDoseWithKnob(0,7,0,3,1);advance(1800);
    if(c=="proto-group-disabled"){configuredMask=1;phase(0,0);}
    setRTCBeforeDue(1764572400U);advance(2);
    if(c=="proto-group-disabled"){expect(sent.empty() && !HW::request.command && state!=ST_BOWL_READY);return;}
    for(int k=1;k<=2;++k){
      expect(state==ST_DISPENSING && sent.size()==size_t(k) && sent.back().wheel==1 && HW::currentPiece==k);
      phase(1,0);advance(35);pass();phase(3,1);advance(2010);
    }
    expect(pendingInspection && prefs.getBool("pending") && prefs.getBool("batch") &&
           !HW::request.command && state==ST_GROUP_HANDOFF && groupConfirmedPieces==2 && sent.size()==2);
    advance(400);expect(sent.size()==2); // no acknowledgement of stopped motor yet
    if(c=="proto-group-late"){pass();phase(0,0);advance(40);expect(state==ST_ALARM && sent.size()==2 && !HW::request.command);return;}
    if(c=="proto-group-back"){testPins[PIN_BACK]=LOW;phase(0,0);advance(50);expect(sent.size()==2 && !HW::request.command);return;}
    if(c=="proto-group-noack"){advance(6000);expect(state==ST_ALARM && sent.size()==2 && !HW::request.command);return;}
    phase(0,0);advance(40);
    expect(state==ST_DISPENSING && sent.size()==3 && sent.back().wheel==3 &&
           sent.back().job>sent.front().job && sent.back().command==Link::DEMO_NUDGE && HW::currentPiece==1);
    phase(1,0);advance(50);pass();phase(3,1);advance(2010);
    expect(state==ST_WAITING && pendingInspection && groupRequestedPieces==3 && groupConfirmedPieces==3 && sent.size()==3 && !HW::testScaleDecisions);
    advance(2000);expect(state==ST_WAITING && sent.size()==3);
    tapSelect();phase(0,0);advance(1400);
    expect(!pendingInspection && !prefs.getBool("pending") && !prefs.getBool("batch") &&
           !HW::request.command && !batchCount && sent.size()==3 && !HW::testScaleDecisions);return;
  }
  const bool grid=c.rfind("proto-grid-",0)==0, manual=c.rfind("proto-manual",0)==0;
  int day=0,hour=7,minute=0,wheel=1,qty=3;
  if(grid) {
    expect(sscanf(c.c_str(),"proto-grid-%d-%d",&day,&qty)==2 && day>=0 && day<7 && qty>=1 && qty<=6);
    const int hours[]={0,3,7,12,17,23,22}, minutes[]={0,1,15,30,45,59,58};
    hour=hours[day];minute=minutes[day];wheel=1+(day+qty)%6;
    configuredMask=1U<<(wheel-1);phase(0,0);
  }
  const bool noisy=c=="proto-manual-noisy";
  if(noisy){installScale(3.f);swingGrams=.9f;}
  enterPrototypeMenu(c!="proto-no-proof");
  if(!noisy)expect(!HW::tared && !sampling);
  expect(!pendingInspection && !scheduledBowlMatches(Beam::snapshot()));
  if(manual) {
    chooseRootRow("Dispense now");expect(screen==SCR_MANUAL_WHEEL);knobTap(0,pickN);
    expect(screen==SCR_MANUAL_QTY);knobTap(qty-1,pickN);
    expect(screen==SCR_MANUAL_CONFIRM && !strcmp(listBuf[0],"Dispense") && !sent.size());
    knobTap(c=="proto-manual-cancel"?1:0,listCount);
    if(c=="proto-manual-cancel"){advance(2500);expect(!activeJob && !sent.size() && !HW::testScaleDecisions);return;}
  }else{
    storeDoseWithKnob(day,hour,minute,wheel,qty);
    const bool immediate=c=="proto-after-save";
    if(!immediate){advance(1700);expect(state==ST_IDLE);}
    if(grid && day==0 && qty==1){
      // Read it back from NVS so the test checks persistent schedule values.
      memset(doses,0,sizeof doses);doseCount=0;loadSchedule();
      expect(doseCount==1 && doses[0].hour==hour && doses[0].days==(1<<day) && doses[0].wheel==wheel);
    }
    if(c=="proto-main" || c=="proto-view" || c=="proto-detail" || c=="proto-edit" || c=="proto-back"){
      tapSelect();expect(screen==SCR_MAIN && state==ST_SETTINGS);
      if(c=="proto-edit"){chooseRootRow("Add a dose");expect(screen==SCR_WHEEL);}
      else if(c!="proto-main"){chooseRootRow("View schedule");expect(screen==SCR_VIEW&&listCount==2);
        if(c=="proto-detail"){knobTap(1,listCount);expect(screen==SCR_DOSE);}
      }
    }
    if(c=="proto-disabled"){configuredMask=0;phase(0,0);}
    if(c=="proto-blocked"){opticalEdge(true);advance(500);}
    if(c=="proto-link-lost"){linked=false;advance(1500);}
    if(c=="proto-reboot-pending"){prefs.putBool("pending",true);loadSchedule();expect(pendingInspection);}
    if(c=="proto-unset-clock"){advance(6000);expect(sent.empty());return;}
    // Dec 1, 2025 is a Monday in the simulated DS3231 local wall time.
    uint32_t due=1764547200U + uint32_t(day*86400L + hour*3600L + minute*60L);
    if(c=="proto-wrong-day")due+=86400;
    setRTCBeforeDue(due);
    if(c=="proto-back")testPins[PIN_BACK]=LOW;
    advance(2);
    if(c=="proto-disabled" || c=="proto-no-proof" || c=="proto-blocked" ||
       c=="proto-back" || c=="proto-wrong-day" || c=="proto-reboot-pending" ||
       c=="proto-edit" || c=="proto-link-lost"){
      expect(sent.empty()&&!HW::request.command && state!=ST_BOWL_READY && !HW::testScaleDecisions);
      testPins[PIN_BACK]=HIGH;phase(0,0);advance(2500);expect(sent.empty());return;
    }
  }
  expect(beamProven() && state==ST_DISPENSING && sent.size()==1 && sent[0].wheel==wheel &&
         sent[0].command==Link::DEMO_NUDGE && sent[0].ordinal==1 && !HW::testScaleDecisions);
  if(c=="proto-manual-miss" || c=="proto-schedule-miss"){
    eightMisses();expect(!HW::testScaleDecisions);return;
  }
  if(c=="proto-extra"){phase(1,0);advance(30);pulseBetweenLoops(12);pulseBetweenLoops(14);pulseBetweenLoops(17);advance(50);isAlarm();return;}
  for(int k=1;k<=qty;++k){
    expect(state==ST_DISPENSING && sent.size()==size_t(k) && sent.back().wheel==wheel &&
           HW::currentPiece==k && sent.back().ordinal==1);
    if(k>1)expect(sent[k-1].job>sent[k-2].job);
    phase(1,0);advance(35);pass();phase(3,1);advance(2010);
    expect(detectedDrops==k && !HW::testScaleDecisions);
  }
  expect(state==ST_WAITING && pendingInspection && sent.size()==size_t(qty));
  // An additional due time while pickup is outstanding must be recorded missed
  // and must never run late when the user eventually clears the previous bowl.
  if(c=="proto-pickup-hold"){
    doses[1]=doses[0];doses[1].minute=1;doseCount=2;
    clockStartEpoch=1764572460U;clockStartMs=millis();advance(1800);
    expect(state==ST_WAITING && sent.size()==size_t(qty) && scheduleNotice);
  }
  tapSelect();phase(0,0);advance(2000);
  expect(sent.size()==size_t(qty) && !HW::request.command && !pendingInspection && !batchCount && !HW::testScaleDecisions);
}


// Compare expected glyphs with the actual mocked physical TFT pixel buffer.
static void expectTftLine(const char* line,int y,int size,uint16_t fg,uint16_t bg) {
  const int w=int(strlen(line))*6*size, h=8*size, left=(320-w)/2;
  GFXcanvas16 sample(w,h);
  sample.fillScreen(bg);sample.setCursor(0,0);sample.setTextWrap(false);
  sample.setTextSize(size);sample.setTextColor(fg);sample.print(line);
  for(int row=0;row<h;++row)
    for(int col=0;col<w;++col)expect(panel.pixels[(y+row)*320+left+col]==sample.getPixel(col,row));
}

// Verified against real beam ISR, firmware UART job IDs, front-panel menu,
// RTC, and NVS. Only the motor status replies and falling pieces are simulated.
static void checkPairedCrossings(const std::string& c) {
  using namespace sim;
  expect(DisplaySettings::BEAM_DEMO_DEFAULT);
  const bool group=c=="double-group-fit" || c=="double-group-over";
  const bool scheduled=c=="double-scheduled6" || c=="double-scheduled-last" || group;
  const bool manual=c=="double-manual2" || c=="double-manual-over4";
  const int quantity=c=="double-setup-over" || c=="double-scheduled-last" || c=="double-group-over"?1:
                     c=="double-scheduled6"?6:(c=="double-manual2" || c=="double-group-fit" ||
                     c=="double-on-eighth" || c=="double-pair-delayed-loop" || c=="double-pair-counter-wrap")?2:3;
  if(scheduled || manual) {
    enterPrototypeMenu();
    if(group){configuredMask=5;phase(0,0);}
    if(scheduled) {
      storeDoseWithKnob(0,7,0,1,quantity);advance(1800);
      if(group){tapSelect();storeDoseWithKnob(0,7,0,3,1);advance(1800);}
      setRTCBeforeDue(1764572400U);advance(2);
    }else{
      chooseRootRow("Dispense now");knobTap(0,pickN);knobTap(quantity-1,pickN);knobTap(0,listCount);
    }
  }else{
    prove();
    if(c=="double-pair-counter-wrap") {
      // Signal edges still go through the ISR; only position its lifetime counter.
      Beam::passages=UINT32_MAX-1;
    }
    startMove(quantity);
  }
  expect(state==ST_DISPENSING && sent.size()==1 && sent.back().ordinal==1 && !sampling);
  HW::testScaleDecisions=0;
  auto finishSingle=[&](unsigned ordinal){
    phase(1,ordinal-1);advance(30);pass(13);phase(3,ordinal);advance(2010);
  };
  // Drop one while moving, one during settle. Allow immediate fail-closed
  // overfill or completion after the observation interval.
  auto finishPair=[&](unsigned ordinal){
    phase(1,ordinal-1);advance(30);pass(11);phase(3,ordinal);advance(50);pass(15);advance(2000);
  };
  auto ensureStopped=[&](size_t issued) {
    expect(state==ST_ALARM && !HW::request.command && pendingInspection &&
           prefs.getBool("pending") && sent.size()==issued && !HW::testScaleDecisions);
    phase(0,0);advance(4000);
    expect(state==ST_ALARM && sent.size()==issued && !HW::request.command);
  };
  auto over=[&](size_t issued,unsigned actual) {
    ensureStopped(issued);
    expect(std::string(alarmMsg)=="EXTRA PIECE" && detectedDrops==actual &&
           requestedQty+1==actual && !batchCount);
    expect(Serial.log.find("Ready for pickup")==std::string::npos);
    const uint16_t bg=panel.color565(255,228,238), fg=panel.color565(110,30,75);
    expectTftLine("EXTRA PIECE",82,2,0xffff,panel.color565(200,0,70));
    char line[48];
    snprintf(line,sizeof(line),"C1: %u detected / %u requested",actual,unsigned(requestedQty));
    expectTftLine(line,177,1,fg,bg);
    if(group) {
      snprintf(line,sizeof(line),"Group: %u detected / %u requested",unsigned(groupConfirmedPieces),unsigned(groupRequestedPieces));
      expectTftLine(line,194,1,panel.color565(180,100,140),bg);
    }
  };
  if(c=="double-three" || c=="double-pair-glitch" || c=="double-pair-jam"
     || c=="double-pair-back" || c=="double-pair-delayed-loop" || c=="double-pair-counter-wrap") {
    phase(1,0);advance(30);
    pulseBetweenLoops(10);pulseBetweenLoops(20); // both between UI polls
    if(c=="double-three")pulseBetweenLoops(13);
    if(c=="double-pair-glitch"){pulseUs(350);elapseUs(6000);}
    if(c=="double-pair-back")testPins[PIN_BACK]=LOW;
    if(c=="double-pair-jam")phase(4,0,1);
    advance(15);
    if(c!="double-pair-delayed-loop" && c!="double-pair-counter-wrap") {
      ensureStopped(1);expect(!detectedDrops);return;
    }
    phase(3,1);advance(2010);
    expect(state==ST_WAITING && detectedDrops==2 && sent.size()==1 && !HW::testScaleDecisions);return;
  }
  if(c=="double-pair-late"){
    phase(1,0);advance(30);pass(10);phase(3,1);advance(1);expect(state==ST_CHECKING);
    elapseUs(2001200);pulseUs(9500);elapseUs(8000);advance(10);
    ensureStopped(1);expect(std::string(alarmMsg)!="EXTRA PIECE"&&!detectedDrops);return;
  }
  if(c=="double-merged"){
    // Two touching physical pieces produce one electrical interruption.
    phase(1,0);advance(30);pass(75);phase(3,1);advance(2010);
    expect(state==ST_DISPENSING && detectedDrops==1 && sent.size()==2 && !HW::testScaleDecisions);return;
  }
  if(c=="double-on-eighth"){
    for(unsigned attempt=1;attempt<=7;++attempt){settleOptical(attempt);cleanMiss(attempt);}
    expect(sent.size()==8&&sent.back().ordinal==8);
    settleOptical(8);advance(1940);pass(11);pass(9);advance(65);
    expect(state==ST_WAITING && detectedDrops==2 && sent.size()==8 && !HW::testScaleDecisions);return;
  }
  if(c=="double-manual-over4"){finishSingle(1);finishSingle(1);finishPair(1);over(3,4);return;}
  finishPair(1);
  if(c=="double-setup-over" || c=="double-group-over" || c=="double-scheduled-last"){
    over(1,2);
    if(group)expect(groupConfirmedPieces==2&&groupRequestedPieces==2&&sent[0].wheel==1);
    return;
  }
  if(group){
    expect(state==ST_GROUP_HANDOFF && sent.size()==1 && !HW::request.command && groupConfirmedPieces==2);
    phase(0,0);advance(10);
    expect(state==ST_DISPENSING && sent.size()==2 && sent.back().wheel==3 && sent.back().ordinal==1);
    finishSingle(1);
    expect(state==ST_WAITING && sent.size()==2 && groupRequestedPieces==3 && groupConfirmedPieces==3);
  }else if(quantity==2){
    expect(state==ST_WAITING && detectedDrops==2 && sent.size()==1);
  }else{
    expect(state==ST_DISPENSING && detectedDrops==2 && sent.size()==2 &&
           sent[1].job==sent[0].job+1 && sent[1].ordinal==1 && sent[1].wheel==1);
    if(c=="double-repeat-miss"){
      settleOptical(1);cleanMiss(2);
      expect(sent.size()==3 && detectedDrops==2 && sent[2].job==sent[1].job && sent[2].ordinal==2);
      finishSingle(2);
      expect(state==ST_WAITING&&detectedDrops==3&&sent.size()==3);
    }else if(quantity==6){
      finishPair(1);
      expect(state==ST_DISPENSING&&detectedDrops==4&&sent.size()==3&&sent[2].job==sent[1].job+1);
      finishPair(1);
      expect(state==ST_WAITING&&detectedDrops==6&&sent.size()==3);
    }else{
      finishSingle(1);
      expect(state==ST_WAITING&&detectedDrops==3&&sent.size()==2);
    }
  }
  size_t issued=sent.size();expect(pendingInspection && !HW::testScaleDecisions);
  advance(3000);expect(state==ST_WAITING && issued==sent.size());
  tapSelect();phase(0,0);advance(1500);
  expect(!pendingInspection && !HW::request.command && issued==sent.size() && !HW::testScaleDecisions);
}

static void expectPassive() {
  expect(sim::sent.empty() && !beamProven() && !calibrationDose && !activeJob);
  expect(benchAction==BENCH_IDLE && HW::request.command==0);
}
static void expectRaw(unsigned total,unsigned subThreshold,unsigned lastWidth) {
  const auto s=Beam::snapshot();
  expect(s.rawPulses==total && s.shortPulses==subThreshold && s.lastPulseUs==lastWidth);
}
// Exercise the actual UART decoder rather than treating a changed session ID
// as a protocol-version test. Recalculate CRC so the version is the only error.
static void testProtocolVersion() {
  struct Frame {
    std::vector<uint8_t> bytes; size_t pos=0;
    void write(const uint8_t* p,size_t n){bytes.insert(bytes.end(),p,p+n);}
    int available(){return int(bytes.size()-pos);}
    int read(){return pos<bytes.size()?bytes[pos++]:-1;}
  } wire;
  Link::Status good{11,42,3,1,0,1,100}, decoded{};
  Link::send(wire,good);
  wire.bytes[2]=Link::VERSION-1;
  const auto n=wire.bytes.size(); const uint16_t sum=Link::crc(wire.bytes.data()+2,n-4);
  wire.bytes[n-2]=sum&0xff; wire.bytes[n-1]=sum>>8;
  expect(!Link::receive(wire,decoded) && decoded.job==0);
  Link::send(wire,good);
  expect(Link::receive(wire,decoded) && decoded.job==good.job);
}
int main(int argc,char**argv){
  using namespace sim;
  const std::string c=argc>1?argv[1]:"one";
  initialize(c=="us-wrap"?4290520:c=="eight-watch-wrap"?UINT32_MAX-30000U:10000U); // micros wraps through the cycle in wrap case
  if(c.rfind("double-",0)==0){checkPairedCrossings(c);return 0;}
  if(c.rfind("proto-",0)==0) {verifyPrototypeFlow(c);return 0;}
  if(c.rfind("eight-",0)==0) {
    const bool manual=c=="eight-manual-pass" || c=="eight-manual-miss";
    const bool scheduled=c=="eight-scheduled-pass";
    const bool two=c=="eight-two-budgets";
    const bool timer=c=="eight-watch-moving" || c=="eight-watch-checking" || c=="eight-watch-wrap";
    const unsigned qty=two?2:1;
    if(DisplaySettings::USE_SCALE_IN_INERT_TESTS)installScale();
    prove();expect(beamProven());
    if(manual || scheduled) {
      enableInertDemoFromPanel();
      if(scheduled) {
        if(!DisplaySettings::USE_SCALE_IN_INERT_TESTS)armDemoFromMenu();
        scheduleDue(qty);advance(2);
      }else {
        chooseRootRow("Dispense now");expect(screen==SCR_MANUAL_WHEEL);knobTap(0,pickN);
        expect(screen==SCR_MANUAL_QTY);knobTap(qty-1,pickN);
        expect(screen==SCR_MANUAL_CONFIRM && !strcmp(listBuf[0],"Dispense"));knobTap(0,2);
        expect(state==ST_BOWL_READY && sent.empty());tapSelect();
      }
    }else {
      pointCalibrationKnob(two?5:4);tapSelect();
      expect(state==ST_BOWL_READY && sent.empty());tapSelect();
    }
    expectOpticalRequest(1,1,1);
    if(c=="eight-manual-miss"){eightMisses();return 0;}
    if(timer){
      const uint32_t first=sent.front().at;
      for(unsigned i=1;i<=6;++i){
        expectOpticalRequest(i,1,i);phase(1,i-1);advance(7000);
        phase(3,i);advance(1);expect(state==ST_CHECKING);cleanMiss(i);
      }
      // The seventh move is within its local motion timeout, but the piece
      // timer is almost expired. Retries must never restart the piece timer.
      expectOpticalRequest(7,1,7);phase(1,6);
      expect(millis()-first>54000U && millis()-first<57000U);
      const bool duringSettle=c=="eight-watch-checking";
      advance((duringSettle?59000U:59999U)-uint32_t(millis()-first));
      if(duringSettle){
        phase(3,7);advance(1);expect(state==ST_CHECKING);
        advance(59999U-uint32_t(millis()-first));
      }
      expect(state==(duringSettle?ST_CHECKING:ST_DISPENSING) && sent.size()==7);
      advance(2);
      expect(state==ST_ALARM && std::string(alarmMsg)=="NO DROP / TIMED OUT" &&
             !HW::request.command && !detectedDrops && sent.size()==7);
      phase(3,7);advance(2200);expect(sent.size()==7);return 0;
    }
    const unsigned firstTarget=c=="eight-calibration-fifth"?5:8;
    for(unsigned piece=1;piece<=qty;++piece){
      const unsigned goal=piece==1?firstTarget:8;
      for(unsigned i=1;i<=goal;++i){
        const size_t total=(piece-1)*firstTarget+i;
        expectOpticalRequest(total,piece,i);
        if(c=="eight-fifth-jam" && i==5){
          phase(4,i-1,1);advance(2200);
          expect(state==ST_ALARM && std::string(alarmMsg)=="JAM" && sent.size()==5 && !HW::request.command);
          phase(3,i);advance(2100);expect(sent.size()==5);return 0;
        }
        phase(1,i-1);advance(two?3000:45);phase(3,i);advance(1);
        expect(state==ST_CHECKING && sent.size()==total);
        if(i<goal) {cleanMiss(total);continue;}
        // A piece arriving at the end of the eighth observation window is
        // accepted as long as both optical edges precede the window deadline.
        if(two)offsetGrams+=.8f;advance(1950);pass(18);advance(40);
        expect(detectedDrops==piece && sent.size()==total+(piece<qty));
      }
    }
    if(two && DisplaySettings::USE_SCALE_IN_INERT_TESTS){offsetGrams=qty*.8f;advance(1600);}
    expect(state==ST_WAITING && pendingInspection && detectedDrops==qty &&
           sent.size()==firstTarget+(two?8:0));
    if(two)expect(uint32_t(millis()-sent.front().at)>60000U); // fresh timer for piece two
    const size_t done=sent.size();
    advance(2200);expect(sent.size()==done && state==ST_WAITING);return 0;
  }
  if(c=="beam-setup-skip-tare" || c=="beam-setup-stuck-hint" || c=="beam-setup-timeout-hint"){
    expect(!DisplaySettings::USE_SCALE_IN_INERT_TESTS && !sampling && !HW::tared);
    pointCalibrationKnob(2);tapSelect();expect(HW::scaleSampling());
    pointCalibrationKnob(3);tapSelect();
    expect(!HW::scaleSampling() && !HW::tared && benchAction==BENCH_BEAM_CHECK && !beamProven());
    if(c=="beam-setup-skip-tare"){
      pass(18);advance(480);expect(beamProven() && std::string(panelCache[4].text).rfind("BEAM PASS",0)==0);
      pointCalibrationKnob(2);tapSelect();expect(HW::scaleSampling());
      pointCalibrationKnob(6);tapSelect();
      expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN &&
             !HW::scaleSampling() && !HW::tared && beamProven());
    }else {
      if(c=="beam-setup-stuck-hint"){opticalEdge(true);advance(800);}
      else advance(BEAM_PROOF_TIMEOUT_MS+470);
      const char *label=c=="beam-setup-stuck-hint"?"BEAM blocked":"BEAM: no clean passage";
      expect(!beamProven() && benchAction==BENCH_IDLE && std::string(panelCache[4].text).rfind(label,0)==0);
    }
    expect(!HW::request.command && sent.empty());return 0;
  }
  if(c.rfind("auto-",0)==0) {
    expect(!DisplaySettings::USE_SCALE_IN_INERT_TESTS && !sampling && !HW::tared);
    prove();enableInertDemoFromPanel();
    HW::testScaleDecisions=0;
    if(c=="auto-menu-saved-two")savePanelSchedule();
    if(c!="auto-unarmed" && c!="auto-menu-saved-two"){
      armDemoFromMenu(c=="auto-arm-default-cancel");
      expect(scheduledBowlMatches(Beam::snapshot())==(c!="auto-arm-default-cancel"));
      expect(!HW::testScaleDecisions && sent.empty());
    }
    if(c=="auto-stale-link"){
      linked=false;advance(950);expect(!HW::linkAlive());
      linked=true;phase(0,0);advance(20);expect(HW::linkReady());
    }
    if(c=="auto-stale-passage")pass();
    if(c=="auto-stale-glitch"){pulseUs(400);advance(10);}
    if(c=="auto-stale-block")opticalEdge(true);
    if(c=="auto-reboot-pending"){
      prefs.putBool("batch",true);prefs.putBool("pending",true);
      loadSchedule();expect(pendingInspection);
    }
    const bool group=c=="auto-queued-after-pickup";
    const uint8_t qty=c=="auto-menu-saved-two"?2:1;
    if(group){configuredMask=3;phase(0,0);}
    if(c=="auto-menu-saved-two"){
      // use the row actually saved in NVS, not the scheduleDue() fixture
      clockStartEpoch=1764604799U;clockStartMs=millis();clockConnected=true;
      advance(1000);expect(sent.empty());
    }else scheduleDue(qty,group);
    if(c=="auto-back-due")testPins[PIN_BACK]=LOW;
    advance(1); // no user input occurs at the due minute, except the Back test
    expect(lastAttemptMinute && !HW::testScaleDecisions);
    if(c=="auto-back-due" || c=="auto-reboot-pending" || c=="auto-unarmed" ||
       c=="auto-stale-passage" || c=="auto-stale-glitch" || c=="auto-stale-block" ||
       c=="auto-arm-default-cancel" || c=="auto-stale-link"){
      expect(sent.empty() && HW::request.command==0 && state!=ST_BOWL_READY);
      if(c=="auto-stale-block")opticalEdge(false);
      testPins[PIN_BACK]=HIGH;advance(3000);
      expect(sent.empty() && !HW::testScaleDecisions);
      return 0;
    }
    expectOpticalRequest(1,1,1);expect(!scheduledBowlMatches(Beam::snapshot()));
    if(c=="auto-miss-limit"){
      eightMisses();expect(!HW::testScaleDecisions);return 0;
    }
    if(c=="auto-extra"){
      phase(1,0);advance(20);pass();pass();advance(20);
      isAlarm();expect(!HW::testScaleDecisions);return 0;
    }
    for(unsigned i=1;i<=qty;++i) {
      const bool retry=i==1 && c=="auto-menu-saved-two";
      if(retry){settleOptical(1);cleanMiss(1);expectOpticalRequest(2,1,2);}
      const unsigned at=retry?2:1;
      phase(1,at-1);advance(35);pass();phase(3,at);advance(1);
      for(unsigned t=0;t<4;++t){phase(3,at);advance(15);} // repeat acknowledgements
      advance(1950);expect(detectedDrops==i);
      if(i<qty)expectOpticalRequest(3,2,1);
    }
    expect(state==ST_WAITING && !HW::testScaleDecisions && pendingInspection);
    const size_t firstCount=sent.size();
    advance(2200);expect(state==ST_WAITING && sent.size()==firstCount);
    tapSelect();phase(0,0);advance(30); // visual pickup acknowledgement
    if(group){
      expect(sent.size()==firstCount+1 && sent.back().wheel==2 &&
             sent.back().command==Link::DEMO_NUDGE && sent.back().job!=sent.front().job);
      phase(1,0);advance(50);pass();phase(3,1);advance(2010);expect(state==ST_WAITING);
      tapSelect();phase(0,0);advance(30);
    }
    expect(!pendingInspection && !batchCount && !HW::testScaleDecisions &&
           !scheduledBowlMatches(Beam::snapshot()) && !HW::request.command);
    const size_t completed=sent.size();
    advance(4300);expect(sent.size()==completed); // cannot replay in this minute
    if(c=="auto-menu-saved-two"){
      // A future date with the same weekday and schedule still needs a new arm.
      clockStartEpoch=1764604799U+7U*24U*3600U;
      clockStartMs=millis();advance(1100);
      expect(sent.size()==completed && state!=ST_BOWL_READY && !HW::testScaleDecisions);
    }
    return 0;
  }
  if(c.rfind("inert-",0)==0 || c=="normal-multi-missing" || c=="normal-multi-occupied"){
    expect(!DisplaySettings::USE_SCALE_IN_INERT_TESTS); // this binary is the shipped default
    if(c=="inert-missing-proof"){request(2);tapSelect();expect(!beamProven() && sent.empty());return 0;}
    prove();expect(beamProven());
    if(c=="normal-multi-missing" || c=="normal-multi-occupied"){
      if(c=="normal-multi-occupied")installScale(3);
      inCalibration=false;enterIdle();HW::testScaleDecisions=0;
      startDispense(1,2);expect(state==ST_BOWL_READY && sent.empty());tapSelect();advance(2100);
      expect(state==ST_ALARM && sent.empty() && HW::testScaleDecisions>0);return 0;
    }
    const bool scheduled=(c=="inert-schedule-armed" || c=="inert-schedule-zero");
    const bool manual=(c=="inert-manual-occupied");
    if(c=="inert-two-unstable"){installScale(9);swingGrams=4.f;advance(1400);}
    if(c=="inert-two-unplugged" || c=="inert-retry-gain" || c=="inert-schedule-zero")installScale();
    if(manual)installScale(6);
    if(scheduled || manual)enableInertDemoFromPanel();
    if(c=="inert-schedule-armed"){
      armDemoFromMenu();expect(scheduledBowlMatches(Beam::snapshot()));
    }
    const unsigned qty=(c=="inert-single-missing" || c=="inert-pickup-held" ||
      c=="inert-duplicate" || c=="inert-missed-limit" || c=="inert-retry-gain" ||
      c=="inert-stop" || c=="inert-fault" || c=="inert-three-in-one-step")?1:2;
    HW::testScaleDecisions=0;
    if(scheduled){
      scheduleDue(qty);advance(2);
      if(c=="inert-schedule-zero"){
        // A quiet calibrated scale cannot substitute for the prior visual arm.
        expect(state==ST_ALARM && sent.empty() && !HW::testScaleDecisions);
        advance(1600);expect(sent.empty());return 0;
      }
    }else if(manual){startDispense(1,qty);advance(2);}
    else{request(qty);}
    if(!scheduled){
      expect(state==ST_BOWL_READY && sent.empty());advance(600);
      expect(state==ST_BOWL_READY && sent.empty() && HW::testScaleDecisions==0);
      tapSelect();
    }
    expectOpticalRequest(1,1,1);
    if(c=="inert-stop" || c=="inert-fault"){
      if(c=="inert-stop")testPins[PIN_BACK]=LOW;else phase(4,0,1);
      advance(600);isAlarm();expect(!detectedDrops && !HW::testScaleDecisions);return 0;
    }
    if(c=="inert-three-in-one-step"){
      phase(1,0);advance(20);pass();pass();pass();advance(20);
      isAlarm();expect(!HW::testScaleDecisions);return 0;
    }
    if(c=="inert-missed-limit"){
      eightMisses();expect(!HW::testScaleDecisions);return 0;
    }
    const bool retry=(c=="inert-retry-gain");
    if(retry){
      offsetGrams=5;settleOptical(1);cleanMiss(1);
      expectOpticalRequest(2,1,2);expect(!HW::testScaleDecisions);
    }
    for(unsigned i=1;i<=qty;++i){
      const unsigned attempt=retry?2:1;
      phase(1,attempt-1);advance(70);
      if(c=="inert-two-unplugged" && i==1){sampling=false;advance(600);}
      pass();
      if(c=="inert-duplicate"){for(int j=0;j<5;++j){phase(3,attempt);advance(15);}}
      else{phase(3,attempt);advance(1);}
      expect(state==ST_CHECKING);
      if(c=="inert-pickup-held"){
        advance(1960);testPins[PIN_SELECT]=LOW;advance(100);
      }else advance(2010);
      expect(detectedDrops==i && HW::testScaleDecisions==0);
      if(i<qty)expectOpticalRequest(i+1,i+1,1);
    }
    expect(state==ST_WAITING && sent.size()==qty+unsigned(retry) && pendingInspection);
    if(c=="inert-pickup-held"){testPins[PIN_SELECT]=HIGH;advance(85);}
    advance(2500);expect(state==ST_WAITING && pendingInspection);
    tapSelect();
    expect(!pendingInspection && HW::request.command==0 && sent.size()==qty+unsigned(retry));
    expect(HW::testScaleDecisions==0);
    return 0;
  }
  if(c=="menu-tare-complete" || c=="menu-tare-timeout" || c=="menu-tare-back" || c=="menu-tare-cancel"){
    using R=HW::TareResult;
    sampling=c!="menu-tare-timeout"; nextTime=millis();advance(500);
    pointCalibrationKnob(6);tapSelect();
    chooseRootRow("Zero empty bowl");
    expect(screen==SCR_TARE && !HW::scaleSampling() && HW::tareResult()==R::None);
    const char *label=c=="menu-tare-cancel"?"Cancel":"Zero empty bowl";
    expect(listCount==2);int index=!strcmp(listBuf[0],label)?0:1;expect(!strcmp(listBuf[index],label));
    testKnob=((2*index+1)*4096)/(2*listCount);advance(100);tapSelect();
    if(c=="menu-tare-cancel"){
      expect(screen==SCR_MAIN && !HW::scaleSampling() && HW::tareResult()==R::None && sent.empty());return 0;
    }
    expect(screen==SCR_TARE_RESULT && menuTareDrawn && menuTareShown==R::Sampling &&
           HW::scaleSampling() && !HW::tared);
    tapSelect();expect(screen==SCR_TARE_RESULT && HW::tareResult()==R::Sampling);
    if(c=="menu-tare-back"){
      testPins[PIN_BACK]=LOW;advance(43);testPins[PIN_BACK]=HIGH;advance(45);
      expect(screen==SCR_MAIN && HW::scaleSampling() && HW::tareResult()==R::Sampling);
    }
    advance(sampling?2700:7600);
    expect(!HW::scaleSampling() && HW::tareResult()==(sampling?R::Recorded:R::TimedOut));
    expect(HW::tared==sampling && !HW::request.command && sent.empty());
    if(c=="menu-tare-back"){expect(screen==SCR_MAIN);return 0;}
    // A result remains available to read until explicitly dismissed.
    expect(screen==SCR_TARE_RESULT && menuTareDrawn && menuTareShown==HW::tareResult());
    advance(4200);expect(screen==SCR_TARE_RESULT && menuTareShown==HW::tareResult());
    if(c=="menu-tare-complete")tapSelect();
    else {testPins[PIN_BACK]=LOW;advance(43);testPins[PIN_BACK]=HIGH;advance(45);}
    expect(state==ST_SETTINGS && screen==SCR_MAIN && !inCalibration && sent.empty());return 0;
  }
  if(c=="ui-tare-success" || c=="ui-tare-unstable" || c=="ui-tare-timeout" ||
     c=="ui-tare-repeat" || c=="ui-tare-recover" || c=="ui-tare-repeat-fails" ||
     c=="ui-tare-double-tap" || c=="ui-tare-interrupted"){
    using R=HW::TareResult;
    expect(HW::tareResult()==R::None);
    auto panelBegins=[](const char *prefix){return std::string(panelCache[4].text).rfind(prefix,0)==0;};
    auto selectTare=[&](){
      pointCalibrationKnob(2);tapSelect();
      expect(HW::scaleSampling() && HW::tareResult()==R::Sampling && !HW::tared);
      advance(450);expect(!panelBegins("Tare complete") && !panelBegins("Tare failed"));
    };
    const bool unstable=c=="ui-tare-unstable" || c=="ui-tare-recover";
    sampling=c!="ui-tare-timeout";nextTime=millis();
    swingGrams=unstable?1.5f:0.f; offsetGrams=0;
    selectTare();
    if(c=="ui-tare-double-tap"){
      const uint32_t acquiredAt=HW::batchAt;tapSelect();
      expect(HW::scaleSampling() && HW::batchAt==acquiredAt && HW::tareResult()==R::Sampling);
    }
    if(c=="ui-tare-interrupted"){
      testPins[PIN_BACK]=LOW;advance(43);testPins[PIN_BACK]=HIGH;advance(45);
      expect(!HW::scaleSampling() && HW::tareResult()==R::Interrupted && !HW::tared);
      advance(2600);expect(!HW::tared && HW::tareResult()==R::Interrupted && sent.empty());return 0;
    }
    advance(sampling?2300:7600);
    expect(!HW::scaleSampling() && sent.empty() && HW::request.command==0);
    if(unstable || !sampling){
      expect(HW::tareResult()==(sampling?R::Unstable:R::TimedOut) && !HW::tared);
      expect(panelBegins("Tare failed"));
    }else{
      expect(HW::tareResult()==R::Recorded && HW::tared && std::fabs(HW::zero-origin)<=1.);
      expect(panelBegins("Tare complete"));
    }
    if(c=="ui-tare-repeat" || c=="ui-tare-recover"){
      // The second press gets a fresh zero and new feedback, even though the knob
      // never leaves "TARE empty tray". Previous success or failure cannot linger.
      swingGrams=0;offsetGrams=0.75f;advance(1200);
      selectTare();advance(2300);
      const double expected=origin+0.75f*HW::cfg.countsPerGram;
      expect(HW::tareResult()==R::Recorded && !HW::scaleSampling() && HW::tared);
      expect(std::fabs(HW::zero-expected)<=1. && panelBegins("Tare complete"));
    }
    if(c=="ui-tare-repeat-fails"){
      sampling=false;
      selectTare();advance(7600);
      expect(!HW::tared && !HW::scaleSampling() && HW::tareResult()==R::TimedOut);
      expect(panelBegins("Tare failed"));
    }
    expect(inCalibration && state==ST_IDLE && !HW::request.command && sent.empty());
    return 0;
  }
  if(c=="ui-calibration-round-trip" || c=="ui-calibration-proof-busy" ||
     c=="ui-calibration-offline" || c=="ui-calibration-inspection"){
    // All navigation goes through the pot and physical switches. Find the
    // visible settings row by name so this checks both its label and dispatcher.
    pointCalibrationKnob(6);tapSelect();
    expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN && sent.empty());
    int calRow=-1;
    for(int i=0;i<listCount;++i)
      if(std::string(listBuf[i]).find("Calibration")!=std::string::npos){expect(calRow<0);calRow=i;}
    expect(calRow>=0);
    testKnob=((2*calRow+1)*4096)/(2*listCount);
    advance(100);
    expect(sel==calRow && !inCalibration && sent.empty());
    tapSelect();
    expect(inCalibration && !calibrationDose && state==ST_IDLE && sent.empty());
    if(c=="ui-calibration-proof-busy"){
      pointCalibrationKnob(3);tapSelect();expect(benchAction==BENCH_BEAM_CHECK);
    }
    if(c=="ui-calibration-offline"){
      linked=false;advance(800);expect(!HW::linkAlive());
    }
    if(c=="ui-calibration-inspection")pendingInspection=true;
    pointCalibrationKnob(6);tapSelect();
    if(c=="ui-calibration-proof-busy"){
      expect(inCalibration && benchAction==BENCH_BEAM_CHECK && !beamProven());
      testPins[PIN_BACK]=LOW;advance(43);testPins[PIN_BACK]=HIGH;advance(45);
      expect(benchAction==BENCH_IDLE && !beamProven());
      tapSelect(); // recovery after the operator cancels the check
      expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN);
    }else if(c=="ui-calibration-offline"){
      expect(inCalibration && state==ST_IDLE);
    }else if(c=="ui-calibration-inspection"){
      expect(!inCalibration && state==ST_ALARM && pendingInspection);
    }else{
      expect(!inCalibration && state==ST_SETTINGS && screen==SCR_MAIN);
      testPins[PIN_BACK]=LOW;advance(43);testPins[PIN_BACK]=HIGH;advance(45);
      expect(!inCalibration && state==ST_IDLE);
    }
    expect(sent.empty() && HW::request.command==0);
    return 0;
  }
  if(c=="ui-one" || c=="ui-two" || c=="ui-no-proof" || c=="ui-back" ||
     c=="ui-menu" || c=="ui-two-no-scale" || c=="ui-active-proof"){
    // Drive only ADC/button inputs here, including the very first chute proof.
    // No serial command, direct start routine or synthetic button event is used.
    if(c=="ui-menu"){
      pointCalibrationKnob(6); tapSelect();
      expect(!inCalibration && sent.empty() && HW::request.command==0);
      return 0;
    }
    const bool many=c=="ui-two" || c=="ui-two-no-scale";
    if(c=="ui-two")installScale();
    if(c!="ui-no-proof"){
      pointCalibrationKnob(3); tapSelect();
      expect(benchAction==BENCH_BEAM_CHECK && !beamProven() && sent.empty());
      if(c=="ui-active-proof"){
        pointCalibrationKnob(4); tapSelect();
        expect(benchAction==BENCH_BEAM_CHECK && !calibrationDose && sent.empty());
        return 0;
      }
      pass(15);advance(50);
      expect(beamProven() && benchAction==BENCH_IDLE && sent.empty());
    }
    pointCalibrationKnob(many?5:4);
    tapSelect();
    expect(sent.empty() && HW::request.command==0);
    if(c=="ui-no-proof"){
      expect(!beamProven() && !activeJob && state!=ST_BOWL_READY);
      return 0;
    }
    if(c=="ui-two-no-scale"){
      if(state==ST_BOWL_READY)tapSelect();
      advance(600);
      expect(state==ST_ALARM && sent.empty() && HW::request.command==0);
      return 0;
    }
    expect(state==ST_BOWL_READY && requestedQty==(many?2:1) && activeWheel==1);
    advance(900); // The Select used to choose a test must never start motion.
    expect(state==ST_BOWL_READY && sent.empty() && HW::request.command==0);
    if(c=="ui-back"){
      testPins[PIN_BACK]=LOW; advance(43);
      testPins[PIN_BACK]=HIGH; advance(45);
      expect(state==ST_ALARM && sent.empty() && HW::request.command==0);
      return 0;
    }
    tapSelect(); checkMotion(1);
    for(int i=1;i<=(many?2:1);++i){
      phase(1,0);advance(50);pass();if(many)offsetGrams+=0.6f;stopMove();
      advance(1990);checkMotion(i);advance(16);
      if(many && i==1){expect(state==ST_DISPENSING);checkMotion(2);}
    }
    if(many){expect(state==ST_WEIGHING);advance(1500);}
    expect(state==ST_WAITING && detectedDrops==(many?2:1));
    if(many){
      tapSelect();expect(state==ST_WAITING && pendingInspection);
      offsetGrams=0;advance(1500);
    }
    tapSelect();
    expect(inCalibration && !calibrationDose && !pendingInspection && HW::request.command==0);
    checkMotion(many?2:1);return 0;
  }
  if(c=="pulse-boundaries") {
    expect(Beam::snapshot().ready);
    expectRaw(0,0,0);
    for (const uint32_t width : {1U, 250U, 999U}) {
      const auto initial=Beam::snapshot();
      pulseUs(width); elapseUs(5000);
      const auto seen=Beam::snapshot();
      expect(seen.clear && seen.passages==0 && seen.glitches==initial.glitches+1);
      expectRaw(initial.rawPulses+1,initial.shortPulses+1,width);
    }
    pulseUs(1000); elapseUs(4999);
    const auto pending=Beam::snapshot();
    expect(pending.clear && !pending.ready && pending.passages==0);
    expectRaw(4,3,1000);
    elapseUs(1);
    const auto settled=Beam::snapshot();
    expect(settled.ready && settled.passages==1 && settled.glitches==3);
    expectRaw(4,3,1000);
    expectPassive(); return 0;
  }
  if(c=="pulse-proof") {
    startProof(); pulseUs(300); advance(110);
    expect(Beam::snapshot().passages==0 && Beam::snapshot().glitches==1);
    expectRaw(1,1,300);
    expectPassive();
    request(); tapSelect(); expectPassive(); return 0;
  }
  if(c=="pulse-interleaved") {
    pulseUs(1500); elapseUs(4999);
    pulseUs(2000); elapseUs(5000);
    const auto s=Beam::snapshot();
    expectRaw(2,0,2000);
    expect(s.ready && s.passages==0 && s.glitches>0); expectPassive(); return 0;
  }
  if(c=="pulse-boot-blocked") {
    GPIO.in=0; Beam::begin(); elapseUs(10000);
    expect(!Beam::snapshot().clear); opticalEdge(false); elapseUs(5000);
    const auto s=Beam::snapshot();
    expectRaw(0,0,0);
    expect(s.ready && !s.passages); expectPassive(); return 0;
  }
  if(c=="pulse-in-motion") {
    prove(); startMove(); pulseUs(999); advance(5);
    isAlarm(); expect(detectedDrops==0); return 0;
  }
  if(c=="pulse-serial") {
    expect(Serial.log.find("BEAM RAW pulses=0 short=0 last_us=0\n")!=std::string::npos);
    syncLiveReport();
    pulseUs(4000); elapseUs(5000); pulseUs(750); elapseUs(5000);
    Serial.txSpace=4; advance(210);
    expect(Serial.log.find("BEAM RAW")==std::string::npos);
    Serial.txSpace=128; advance(110);
    expectLive("CLEAR",1,1,1,1);
    expect(Serial.log.find("BEAM RAW pulses=2 short=1 last_us=750\n")!=std::string::npos);
    Serial.log.clear(); advance(200);
    expect(Serial.log.find("BEAM RAW")==std::string::npos);
    advance(2000); // a late-opening serial monitor still receives a quiet baseline
    expect(Serial.log.find("BEAM RAW pulses=2 short=1 last_us=750\n")!=std::string::npos);
    expectPassive(); return 0;
  }
  if(c=="live-idle") {
    expectLive("CLEAR",0,0,0,0); // visible at startup without any commands
    syncLiveReport(); // opening Serial Monitor after boot
    for(unsigned i=0; i<10; ++i) {
      advance(99); expect(liveLineCount()==0);
      advance(1); expect(liveLineCount()==1);
      expectLive("CLEAR",0,0,0,0); Serial.log.clear();
    }
    opticalEdge(true); advance(99); expect(liveLineCount()==0);
    advance(1); expect(liveLineCount()==1);
    expectLive("BLOCKED",0,0,0,0);
    advance(350); expectLive("BLOCKED (held)",0,0,0,0);
    opticalEdge(false); advance(100);
    expectLive("CLEAR",0,0,1,1); // long obstruction is a glitch
    expectPassive(); return 0;
  }
  if(c=="live-short") {
    inCalibration=false; // normal UI, no active test, no serial commands
    syncLiveReport();
    const uint32_t start=millis();
    pulseBetweenLoops(3); pulseBetweenLoops(4); pulseBetweenLoops(0);
    advance(100-(millis()-start));
    expectLive("CLEAR",2,2,1,1); // both good pulses and a rejected one survived
    expect(liveLineCount()==1);
    Serial.log.clear(); advance(100);
    expect(liveLineCount()==1);
    expectLive("CLEAR",2,0,1,0); // next 100 ms sample reports unchanged totals
    expectPassive(); return 0;
  }
  if(c=="live-backpressure") {
    Serial.log.clear(); Serial.txSpace=8;
    pulseBetweenLoops(7); advance(2450); pulseBetweenLoops(9); advance(100);
    expect(liveLineCount()==0 && Serial.log.find("BEAM LIVE")==std::string::npos);
    Serial.txSpace=128; advance(120);
    expectLive("CLEAR",2,2,0,0); // do not consume deltas until the UART has room
    expectPassive(); return 0;
  }
  if(c=="passive"){command("STATUS"); advance(60);expect(sent.empty()&&!beamProven());pass();command("STATUS"); expect(!beamProven()&&sent.empty());return 0;}
  if(c=="no-proof"){request();tapSelect();expect(sent.empty()&&!beamProven());return 0;}
  if(c=="proof-blocked"){opticalEdge(true);advance(100);startProof();advance(400);expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-glitch"){startProof();opticalEdge(true);opticalEdge(false);advance(10);expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-timeout"){startProof();advance(70000);pass();expect(!beamProven()&&sent.empty());return 0;}
  if(c=="proof-stop"){startProof();command("STOP");advance(10);pass();expect(!beamProven()&&sent.empty());return 0;}
  prove();expect(beamProven()&&sent.empty());expect(!HW::scaleReady());
  if(c=="retry-guard-race"){
    startMove();stopMove();advance(2120);
    expect(sent.size()==1 && !detectedDrops);
    // Simulate an ISR inside one main-loop turn, after it took its final
    // clear snapshot. A late piece must invalidate a proposed retry even if
    // the checker and service are called back-to-back in normal operation.
    elapseUs(65000);
    const auto event=checkSettledDrop(Beam::snapshot());
    pulseUs(2200);elapseUs(6000);
    serviceSettledDrop(event);advance(1100);
    isAlarm();expect(!detectedDrops);return 0;
  }
  if(c=="retry-weight-veto" || c=="retry-weight-per-item-veto"){
    installScale();const bool many=c=="retry-weight-per-item-veto";
    startMove(many?2:1);
    if(many){
      pass();offsetGrams=.8f;stopMove();advance(2010);
      expectOpticalRequest(2,2,1);phase(1,0);advance(40);
    }
    offsetGrams+=1.1f; // independent, sustained increase despite NO beam event for this item
    stopMove();advance(4500);
    expect(state==ST_ALARM && HW::request.command==0 && pendingInspection);
    expect(sent.size()==(many?2U:1U) && detectedDrops==(many?1:0));return 0;
  }
  if(c=="retry-on-second" || c=="retry-multi" || c=="retry-stale" ||
     c=="retry-jam" || c=="retry-guard-back" || c=="retry-guard-stop" ||
     c=="retry-guard-late" || c=="retry-guard-raw" || c=="retry-guard-extra" ||
     c=="retry-guard-link"){
    const bool many=c=="retry-multi";
    if(many)installScale();
    startMove(many?2:1);expectOpticalRequest(1,1,1);settleOptical(1);
    if(c.find("retry-guard-")==0){
      advance(2040);expect(sent.size()==1 && detectedDrops==0);
      if(c=="retry-guard-back")testPins[PIN_BACK]=LOW;
      if(c=="retry-guard-stop")command("STOP");
      if(c=="retry-guard-link"){HW::havePeer=false;linked=false;HW::refreshLink();}
      if(c=="retry-guard-late")pass(8);
      if(c=="retry-guard-raw"){pulseUs(400);elapseUs(6000);}
      if(c=="retry-guard-extra"){pulseUs(2000);elapseUs(6000);pulseUs(2000);elapseUs(6000);}
      advance(1500);isAlarm();expect(!detectedDrops);return 0;
    }
    cleanMiss(1);expectOpticalRequest(2,1,2);
    if(c=="retry-jam"){phase(4,1,1);advance(250);expect(state==ST_ALARM && HW::request.command==0 && sent.size()==2);return 0;}
    if(c=="retry-stale"){
      for(int i=0;i<5;++i){phase(3,1);advance(40);}
      expectOpticalRequest(2,1,2); // repeated DONE for move 1 didn't settle or reissue move 2
    }
    phase(1,1);advance(50);pass();if(many)offsetGrams=.8f;
    phase(3,2);advance(1);expect(state==ST_CHECKING);
    advance(1990);expect(sent.size()==2 && !detectedDrops);advance(30);
    if(!many){
      expect(state==ST_WAITING && detectedDrops==1 && sent.size()==2);
      advance(3000);expect(sent.size()==2);return 0;
    }
    expectOpticalRequest(3,2,1);
    settleOptical(1);cleanMiss(3);expectOpticalRequest(4,2,2);
    settleOptical(2);cleanMiss(4);expectOpticalRequest(5,2,3);
    phase(1,2);advance(45);pass();offsetGrams+=.8f;phase(3,3);advance(2010);
    expect(state==ST_WEIGHING && detectedDrops==2 && sent.size()==5);
    advance(1500);expect(state==ST_WAITING && sent.size()==5);return 0;
  }
  if(c=="retry-normal-manual" || c=="retry-normal-scheduled" || c=="retry-normal-unverified" ||
     c=="retry-demo-schedule" || c=="retry-demo-manual" || c=="retry-demo-cancel" ||
     c=="retry-demo-unchanged-knob" || c=="retry-demo-disable"){
    const bool demo=c=="retry-demo-schedule" || c=="retry-demo-manual";
    const bool manual=c=="retry-normal-manual" || c=="retry-normal-unverified" || c=="retry-demo-manual";
    if(c!="retry-normal-unverified")installScale();
    if(demo || c=="retry-demo-cancel" || c=="retry-demo-unchanged-knob" || c=="retry-demo-disable"){
      pointCalibrationKnob(6);tapSelect();
      const auto saved=Preferences::values;
      chooseRootRow("Inert demo retries");
      // An extra tap with the knob still where it entered the menu must cancel.
      expect(listCount==2 && !strcmp(listBuf[sel],"Cancel"));
      if(c!="retry-demo-unchanged-knob"){
        const char *label=(demo || c=="retry-demo-disable")?"Enable for inert pieces":"Cancel";
        const int pick=!strcmp(listBuf[0],label)?0:1;expect(!strcmp(listBuf[pick],label));
        testKnob=((2*pick+1)*4096)/(2*listCount);advance(100);expect(sel==pick);
      }
      tapSelect();
      expect(sent.empty() && Preferences::values==saved);advance(1550);
      if(c=="retry-demo-disable"){
        chooseRootRow("Inert demo retries");
        const int disable=!strcmp(listBuf[0],"Disable demo retries")?0:1;
        expect(!strcmp(listBuf[disable],"Disable demo retries"));
        testKnob=((2*disable+1)*4096)/(2*listCount);advance(100);tapSelect();
        expect(sent.empty() && Preferences::values==saved);
      }
    }
    if(manual){
      inCalibration=false;enterIdle();startDispense(1,1);expect(state==ST_BOWL_READY);tapSelect();
    }else{
      if(demo && !DisplaySettings::USE_SCALE_IN_INERT_TESTS)armDemoFromMenu();
      scheduleDue(1);advance(2);
    }
    expectOpticalRequest(1,1,1,demo);settleOptical(1);
    if(demo){cleanMiss(1);expectOpticalRequest(2,1,2);}
    else{advance(4200);isAlarm();expect(!detectedDrops);}
    return 0;
  }
  if(c=="proof")return 0;
  if(c=="bad-input"){for(const char* txt:{"BEAM 0","BEAM 7","BEAM 01","BEAM 2x","BEAM 1 2","DELTA 0","DELTA 2x"}){
    command(txt);advance(2);expect(sent.empty()&&!calibrationDose);}return 0;}
  if(c=="dispense-alias"||c=="delta-alias"){
    command(c=="dispense-alias"?"DISPENSE":"DELTA 1");advance(1);expect(state==ST_BOWL_READY&&sent.empty());
    tapSelect();expect(sent.size()==1&&HW::request.command==Link::DEMO_NUDGE);return 0;}
  if(c=="proof-pause"){command("BEAM");command("STEP");advance(1);expect(sent.empty()&&!beamProven());return 0;}
  if(c=="bowl-expired"){request();expect(state==ST_BOWL_READY);advance(120030);expect(state==ST_ALARM&&sent.empty());return 0;}
  if(c=="held-before-bowl"){testPins[PIN_SELECT]=LOW;advance(70);request();expect(state==ST_BOWL_READY&&sent.empty());
    testPins[PIN_SELECT]=HIGH;advance(80);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1);return 0;}
  if(c=="storage-fail"){Preferences::failingKey="pending";request();tapSelect();expect(sent.empty()&&!storageReady);return 0;}
  if(c=="normal-preflight-no-scale"){
    inCalibration=false; doseCount=1; doses[0]={EVERY_DAY,7,0,1,1};
    startDispense(1,1);expect(state==ST_BOWL_READY&&sent.empty());tapSelect();expect(sent.size()==1);return 0;}
  if(c=="same-minute-group" || c=="same-minute-group-back" || c=="same-minute-group-extra"){
    installScale(); configuredMask=3; phase(0,0);
    scheduleDue(1,true); advance(2);checkMotion(1);
    expect(state==ST_DISPENSING && batchCount==2);
    phase(1,0);advance(30);pass();stopMove();advance(2010);expect(state==ST_WAITING);
    advance(1500);expect(sent.size()==1); // second canister stays parked until pickup
    tapSelect();phase(0,0);
    if(c=="same-minute-group-back")testPins[PIN_BACK]=LOW;
    if(c=="same-minute-group-extra"){pulseUs(3500);elapseUs(5000);}
    advance(20);
    if(c=="same-minute-group"){
      expect(sent.size()==2 && sent[1].wheel==2 && sent[1].job!=sent[0].job);
      phase(1,0);advance(50);pass();stopMove();advance(2010);
      expect(state==ST_WAITING);tapSelect();expect(!pendingInspection && !batchCount);
      phase(0,0);advance(5000);expect(sent.size()==2 && HW::request.command==0);
    } else {expect(sent.size()==1 && state==ST_ALARM && HW::request.command==0);}
    return 0;
  }
  if(c=="schedule-reboot-marker"){
    prefs.putBool("batch",true); prefs.putBool("pending",true); prefs.putULong64("lastMin",1);
    loadSchedule();expect(pendingInspection);
    installScale();scheduleDue(1);advance(2000);
    expect(sent.empty() && pendingInspection); return 0;
  }
  if(c=="schedule-single" || c=="schedule-back" || c=="schedule-unarmed" ||
     c=="schedule-armed" || c=="schedule-arm-passage" || c=="schedule-arm-glitch" ||
     c=="schedule-arm-occupied" || c=="schedule-multi"){
    const bool withScale=c=="schedule-single" || c=="schedule-back" || c=="schedule-multi" || c=="schedule-arm-occupied";
    if(withScale)installScale();
    if(c.find("schedule-arm")==0){
      inCalibration=false; enterIdle(); expect(armScheduledBowl()); // operator action in the menu
      if(c=="schedule-arm-passage")pass();
      if(c=="schedule-arm-glitch"){pulseUs(400);advance(10);}
      if(c=="schedule-arm-occupied"){offsetGrams=1.0f;advance(1200);}
    }
    const bool many=c=="schedule-multi";
    scheduleDue(many?2:1);
    if(c=="schedule-back")testPins[PIN_BACK]=LOW;
    advance(1); // actual due minute, inputs collected and scheduler serviced by loop()
    expect(lastAttemptMinute>0);
    if(c=="schedule-back"){
      expect(sent.empty() && !batchCount && !activeJob);
      testPins[PIN_BACK]=HIGH; advance(1500); expect(sent.empty());
      expect(prefs.getULong64("lastMin",0)==lastAttemptMinute);
      return 0;
    }
    if(c=="schedule-unarmed" || c=="schedule-arm-passage" || c=="schedule-arm-glitch" || c=="schedule-arm-occupied"){
      expect(sent.empty()); advance(350); expect(sent.empty());
      if(c!="schedule-arm-occupied"){
        expect(state==ST_BOWL_READY);
        tapSelect(); checkMotion(1);
      }
      return 0;
    }
    expect(state==ST_DISPENSING && pendingInspection);
    checkMotion(1);
    for(int n=1;n<=(many?2:1);++n){
      phase(1,0);advance(50);pass();if(many)offsetGrams+=0.6f;stopMove();
      advance(1990); checkMotion(n); // no next move before the full settle interval
      advance(16);
      if(n<(many?2:1)){expect(state==ST_DISPENSING);checkMotion(n+1);}
    }
    if(many){expect(state==ST_WEIGHING);advance(1500);}
    expect(state==ST_WAITING);checkMotion(many?2:1);
    if(many){offsetGrams=0; advance(1500);}
    tapSelect();expect(!pendingInspection && HW::request.command==0);
    phase(0,0); advance(2000);checkMotion(many?2:1); // can't repeat in same minute
    return 0;
  }
  if(c=="multi-no-scale" || c=="multi-noisy-baseline"){
    if(c=="multi-noisy-baseline"){installScale();swingGrams=0.22f;advance(1500);}
    request(2); tapSelect(); advance(WEIGHT_TIMEOUT_MS+200);
    expect(sent.empty() && state!=ST_WAITING); return 0;
  }
  if(c=="two"||c=="six"||c=="multi-flat"||c=="multi-negative"||c=="multi-noisy"||
     c=="multi-disconnected"||c=="multi-gap"||c=="multi-before-weight-stop"||
     c=="multi-extra-weighing"||c=="multi-weight-no-beam"){
    const int target=c=="six"?6:2;
    installScale(); startMove(target);
    for(int i=1;i<=target;i++){
      if(i>1){phase(1,0);advance(30);}
      if(c=="multi-weight-no-beam"){
        offsetGrams=2.f;stopMove();advance(5500);isAlarm();expect(detectedDrops==0);return 0;
      }
      if(c=="multi-gap" && i==1){sampling=false;advance(350);sampling=true;advance(130);}
      if(c=="two"||c=="six"||c=="multi-disconnected"||c=="multi-gap"||
         c=="multi-before-weight-stop"||c=="multi-extra-weighing")offsetGrams+=0.6f;
      if(c=="multi-negative")offsetGrams-=0.6f;
      pass(); stopMove();
      if(i==target && c=="multi-noisy"){offsetGrams=1.2f;swingGrams=0.3f;}
      if(i==target && c=="multi-disconnected")sampling=false;
      advance(1990); checkMotion(i);
      advance(16);
      if(state==ST_ALARM){
        expect(c=="multi-gap" || c=="multi-disconnected"); checkMotion(i); return 0;
      }
      expect(detectedDrops==i);
      if(i<target){
        checkMotion(i+1);expect(state==ST_DISPENSING && HW::currentPiece==unsigned(i+1));
      }
    }
    expect(state==ST_WEIGHING);
    if(c=="multi-before-weight-stop"){testPins[PIN_BACK]=LOW;advance(2);}
    if(c=="multi-extra-weighing"){pass();}
    if(c!="two" && c!="six"){
      advance(WEIGHT_TIMEOUT_MS+1200);
      expect(state==ST_ALARM && pendingInspection);checkMotion(target);
      return 0;
    }
    advance(1500);expect(state==ST_WAITING && pendingInspection);
    tapSelect();expect(state==ST_WAITING && pendingInspection); // bowl still contains the test pieces
    offsetGrams=0; advance(1500); tapSelect();
    expect(!pendingInspection && HW::request.command==0);checkMotion(target);return 0;
  }

  if(c=="before-arm"){pass();startMove();stopMove();cleanMiss(1);expectOpticalRequest(2,1,2);return 0;}
  if(c=="no-link"){linked=false;advance(1000);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="inspection"){pendingInspection=true;request();tapSelect();expect(sent.empty());return 0;}
  if(c=="held-back"){testPins[PIN_BACK]=LOW;request();advance(30);tapSelect();expect(sent.empty());return 0;}
  if(c=="blocked-before"){opticalEdge(true);advance(25);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="unconfigured"){HW::remote.configuredMask=0;advance(1);request();tapSelect();expect(sent.empty());return 0;}
  if(c=="before-select"){request();expect(state==ST_BOWL_READY);pass();tapSelect();expect(sent.empty());return 0;}
  if(c=="cancel-prompt"){request();expect(state==ST_BOWL_READY);command("STOP");advance(3);tapSelect();expect(sent.empty());return 0;}
  if(c=="back-prompt"){request();testPins[PIN_BACK]=LOW;advance(2);testPins[PIN_BACK]=HIGH;advance(60);tapSelect();expect(sent.empty());return 0;}
  startMove();
  if(c=="lost"){linked=false;advance(1000);isAlarm();return 0;}
  if(c=="jam"){phase(4,0,1);advance(1);isAlarm();return 0;}
  if(c=="stale"){phase(3,1);--HW::remote.job;advance(1500);isAlarm();return 0;}
  if(c=="stop-moving"){command("STOP");advance(10);isAlarm();return 0;}
  if(c=="back-moving"){testPins[PIN_BACK]=LOW;advance(2);isAlarm();return 0;}
  if(c=="stuck"){opticalEdge(true);advance(360);isAlarm();return 0;}
  if(c=="glitch"){opticalEdge(true);opticalEdge(false);advance(10);isAlarm();return 0;}
  if(c=="extra-during"){pass();pass();if(DisplaySettings::BEAM_DEMO_DEFAULT && state!=ST_ALARM){phase(3,1);advance(2200);}advance(1);isAlarm();return 0;}
  if(c=="one"||c=="us-wrap"||c=="extra-check"||c=="extra-review"||c=="extra-pickup"||c=="two"||c=="late-review-block")pass();
  stopMove();
  if(c=="abort-wait"){command("STOP");advance(20);isAlarm();return 0;}
  if(c=="lost-wait"){linked=false;advance(400);isAlarm();return 0;}
  if(c=="no-drop"){
    eightMisses(true);
    return 0;
  }
  if(c=="restore-at-deadline"||c=="restore-before"||c=="restore-just-late"){
    uint32_t from=(micros()-opticalDoneUs)/1000U;advance(1980-from);
    opticalEdge(true);advance(c=="restore-just-late"?21:c=="restore-before"?19:20);
    opticalEdge(false);advance(12);
    if(c=="restore-just-late"){isAlarm();expect(detectedDrops==0);}else expect(state==ST_WAITING&&detectedDrops==1);return 0;}
  if(c=="late-pending"){advance(1999);opticalEdge(true);advance(7);isAlarm();return 0;}
  if(c=="fw-version"){testProtocolVersion();++HW::remote.session;advance(801);isAlarm();return 0;}
  if(c=="after-deadline"){uint32_t t=millis();testMillis=t+2300;opticalEdge(true);testMillis+=25;opticalEdge(false);testMillis+=7;advance(2);isAlarm();return 0;}
  if(c=="dwell"){advance(300);pass();}
  if(c=="extra-check"){advance(300);pass();advance(DisplaySettings::BEAM_DEMO_DEFAULT?2200:1);isAlarm();return 0;}
  advance(2300);expect(state==ST_WAITING&&detectedDrops==1&&sent.size()==1&&pendingInspection);
  if(c=="extra-review" || c=="extra-pickup"){pass();advance(1);isAlarm();return 0;}
  if(c=="late-review-block"){opticalEdge(true);advance(2);tapSelect();isAlarm();return 0;}
  advance(1500);expect(state==ST_WAITING&&pendingInspection);
  tapSelect();expect(!pendingInspection&&HW::request.command==0);checkMotion(1);
}
