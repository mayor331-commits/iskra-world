#pragma once
#include "Protocol.h"

namespace iskra {
enum Scene { JOURNEY, RADIO_OFF, FRONT_OFF, REAR_OFF, CORRUPT, EMERGENCY,
             CHARGE, JAM, RELEASE, BLOCK_RESTART, PIVOT, SCENES };
inline const char* title(Scene s) {
  const char* const names[]={"DRIVE_TURN_REVERSE","NO_COMMAND","NO_FRONT",
   "NO_REAR","BAD_REAR_XOR","STOP","PLUG","STUCK_WHEEL","RELEASE",
   "NO_AUTO_RESTART","PIVOT"};
  return names[unsigned(s)];
}
struct Point {
  uint32_t ms;
  Pair request, target, measured[2];
  Mode mode; Reason why;
};
typedef void (*Trace)(const Point& p);
struct Summary { bool ok; int maxStep; int firstReverse; int faultMs; int zeroMs; };
// Toy model. Drive outputs feed a 1st-order lag. RPM is independently rounded
// for each wheel using illustrative rolling circumferences. Not a motor model.
class VirtualAxle {
  codec::Parser parser;
  float x=0, y=0;
 public:
  bool sample(Pair speed,int a,bool jam,bool damaged,Pair &out) {
    const int lenL=a?832:838, lenR=a?840:835;
    // Arbitrary bench scale. Replace only after a measured speed-mode calibration.
    uint8_t tx[8]; Pair norm={speed.left,speed.right};
    if(!codec::encode(norm,tx))return false;
    const int l=codec::signedWord(tx+2), r=codec::signedWord(tx+4);
    x+=0.12f*(l-x); y+=0.12f*(r-y);
    if(jam) y=0;
    uint8_t rx[18]={0};
    codec::put(rx,0xabcd);
    codec::put(rx+2,uint16_t(l)); codec::put(rx+4,uint16_t(r));
    codec::put(rx+6,uint16_t(nearest(y*60/lenR)));
    codec::put(rx+8,uint16_t(nearest(x*60/lenL)));
    codec::put(rx+10,3600); codec::put(rx+12,225);
    codec::put(rx+16,codec::check(rx,16)); if(damaged)rx[17]^=4;
    Report z={}; bool good=false;
    for(uint8_t c:rx) if(parser.push(c,z)) good=true;
    if(good)out={nearest(z.leftRpm*lenL/60.f),nearest(z.rightRpm*lenR/60.f)};
    return good;
  }
};
inline Summary run(Scene scene,Trace trace=nullptr,uint32_t start=0) {
  const Reason expected[]={NONE,COMMAND_LOST,FRONT_MISSING,REAR_MISSING,REAR_MISSING,
                          ESTOP,PLUGGED_IN,TRACKING,RELEASED,COMMAND_LOST,NONE};
  Drive d; VirtualAxle a[2]; Observation f={}; Command c={};
  Summary s={true,0,-1,-1,0}; bool arc=false,forward=false,turn=false;
  int stable=0; Pair last={0,0};
  const int end=scene==JOURNEY?8800:3400;
  for(int ms=0;ms<=end;ms+=Drive::TICK) {
    uint32_t now=start+uint32_t(ms);
    const bool failure=ms>=2000;
    bool silence=failure && (scene==RADIO_OFF || (scene==BLOCK_RESTART && ms<2480));
    if(!silence) {
      c={ms<100?0:500,0,uint32_t(ms/10),now,ms>=50,ms==50};
      if(scene==JOURNEY) {
        if(ms>=2400) { c.v=375; c.yawMix=125; }
        if(ms>=4100) { c.v=-300; c.yawMix=0; }
        if(ms>=7300) c.v=0;
      }
      if(scene==PIVOT && ms>=100){c.v=0;c.yawMix=200;}
      if(scene==RELEASE && failure)c.hold=false;
    }
    for(int j=0;j<2;j++) {
      if(failure && ((scene==FRONT_OFF && j==0)||(scene==REAR_OFF && j==1))) continue;
      if(a[j].sample(last,j,j==1 && failure && scene==JAM,
                     j==1 && failure && scene==CORRUPT,f.wheel[j])) {
        f.stamp[j]=now; f.valid[j]=true;
      }
    }
    f.stop=failure && scene==EMERGENCY;
    f.charging=failure && scene==CHARGE;
    const Result r=d.step(now,c,f); const Pair v=r.target;
    if(trace) trace({uint32_t(ms),Drive::mix(c.v,c.yawMix),v,{f.wheel[0],f.wheel[1]},r.mode,r.reason});
    if(peak(v)>Drive::VMAX) s.ok=false;
    if(r.mode==FAULT) {
      if(s.faultMs<0)s.faultMs=ms;
      if(peak(v)!=0 || r.reason!=expected[scene]) s.ok=false;
    } else {
      if(s.faultMs>=0)s.ok=false;
      int delta=peak({v.left-last.left,v.right-last.right});
      if(delta>s.maxStep) s.maxStep=delta;
      if(delta>6) s.ok=false;
    }
    if(v.left==500 && v.right==500)forward=true;
    if(v.left==500 && v.right==250) arc=true;
    if(v.left==200 && v.right==-200)turn=true;
    if(scene==JOURNEY && (v.left<0 || v.right<0) && s.firstReverse<0) {
      s.firstReverse=ms; s.zeroMs=stable;
      if(stable<Drive::NEUTRAL) s.ok=false;
    }
    stable=(!peak(v) && peak(f.wheel[0])<=Drive::STOP_EPS &&
            peak(f.wheel[1])<=Drive::STOP_EPS)?stable+Drive::TICK:0;
    last=v;
  }
  if(scene==JOURNEY) s.ok=s.ok && forward && arc && s.firstReverse>4100 && !peak(last)
        && stable>=200 && s.faultMs<0;
  else if(scene==PIVOT) s.ok=s.ok && turn && s.faultMs<0;
  else {
    int due=2000;
    if(scene==RADIO_OFF || scene==BLOCK_RESTART)due=1990+Drive::CMD_AGE;
    if(scene==FRONT_OFF || scene==REAR_OFF || scene==CORRUPT)due=1990+Drive::FB_AGE;
    if(scene==JAM)due=2000+Drive::ERR_MS;
    s.ok=s.ok && forward && s.faultMs==due && d.state().reason==expected[scene];
  }
  return s;
}
} // namespace iskra
