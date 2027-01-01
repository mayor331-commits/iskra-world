#pragma once
#include <stdint.h>
#include <math.h>

// Bench model only. No GPIO, motor transport or real-time scheduler here.
// v and yawMix are in mm/s. Positive yawMix makes the left side faster.
namespace iskra {
struct Pair { int left, right; };
inline int signOf(int n) { return (n>0)-(n<0); }
inline int mag(int n) { return n<0 ? -n : n; } // inputs bounded before use
inline int peak(Pair v) { int a=mag(v.left), b=mag(v.right); return a>b?a:b; }
inline int nearest(float x) { return int(x>=0 ? x+.5f : x-.5f); }
struct Command {
  int v, yawMix;
  uint32_t seq, received;    // receipt time from local monotonic clock
  bool hold, arm;            // arm is a pulse in neutral
};
struct Observation {
  Pair wheel[2];             // front then rear, normalized mm/s
  uint32_t stamp[2];         // last good feedback, local time
  bool valid[2], stop, charging;
};
enum Mode { IDLE, ACTIVE, STOPPING, DWELL, FAULT };
enum Reason { NONE, BAD_COMMAND, COMMAND_LOST, RELEASED, ESTOP, PLUGGED_IN,
              FRONT_MISSING, REAR_MISSING, TIMING, TRACKING };
struct Result { Pair target; Mode mode; Reason reason; };
inline const char *reasonName(Reason code) {
  const char* const labels[]={"OK","BAD_INPUT","COMMAND_LOST","RELEASED","ESTOP",
                              "CHARGING","FRONT_LOST","REAR_LOST","TIMING","TRACKING"};
  return labels[unsigned(code)];
}
inline const char *modeName(Mode m) {
  const char* const words[]={"IDLE","DRIVE","RAMP_DOWN","WAIT_ZERO","LOCKED"};
  return words[unsigned(m)];
}
class Drive {
 public:
  enum { TICK=10, VMAX=600, WINDOW=20, CMD_AGE=250, FB_AGE=100,
         NEUTRAL=200, STOP_EPS=18, MAX_ERR=200, ERR_MS=350 };
  // Vehicle speed cap and axis mixing preserve the requested turning ratio.
  static Pair mix(int v, int yaw) {
    if(v < -VMAX || v > VMAX || yaw < -VMAX || yaw > VMAX) return {0,0};
    Pair x={v+yaw,v-yaw};
    int p=peak(x);
    if(p>VMAX) { x.left=x.left*VMAX/p; x.right=x.right*VMAX/p; }
    return x;
  }
  Drive() { clearFilter(); }
  Result state() const { return {out,mode,why}; }
  // Call once per 10 ms tick. A valid new packet has a strictly newer sequence.
  // Restart requires a new neutral arm edge after letting go. Duplicates age out.
  Result step(uint32_t now, const Command& in, const Observation& fb) {
    bool late=haveTick && uint32_t(now-lastTick)!=TICK;
    haveTick=true; lastTick=now;
    const bool fresh=!haveSeq || (uint32_t(in.seq-lastSeq)>0 && uint32_t(in.seq-lastSeq)<0x80000000UL);
    bool rise=false;
    if(fresh) {
      rise=in.arm && !prevArm; prevArm=in.arm;
      lastSeq=in.seq; haveSeq=true; cmd=in;
    }
    if(fb.stop) return lock(ESTOP);
    if(fb.charging) return lock(PLUGGED_IN);
    if(late) return lock(TIMING);
    if(!fb.valid[0] || uint32_t(now-fb.stamp[0])>=FB_AGE) return lock(FRONT_MISSING);
    if(!fb.valid[1] || uint32_t(now-fb.stamp[1])>=FB_AGE) return lock(REAR_MISSING);
    for(int a=0;a<2;a++) {
      Pair w=fb.wheel[a];
      if(w.left < -5000 || w.left>5000 || w.right < -5000 || w.right>5000) return lock(TRACKING);
    }
    if(!in.hold && mode!=IDLE && mode!=FAULT) return lock(RELEASED);
    if(cmd.v < -VMAX || cmd.v>VMAX || cmd.yawMix < -VMAX || cmd.yawMix>VMAX) return lock(BAD_COMMAND);
    // An overdue stream may not recover by slipping in a late packet on this tick.
    if(mode!=IDLE && mode!=FAULT && uint32_t(now-lastGood)>=CMD_AGE) return lock(COMMAND_LOST);
    if(uint32_t(now-cmd.received)>=CMD_AGE) return lock(COMMAND_LOST);
    if(fresh) lastGood=cmd.received;
    const bool still=peak(fb.wheel[0])<=STOP_EPS && peak(fb.wheel[1])<=STOP_EPS;
    if(mode==IDLE || mode==FAULT) {
      if(fresh && !cmd.hold && !cmd.arm && !cmd.v && !cmd.yawMix) ready=true;
      if(rise && ready && cmd.hold && !cmd.v && !cmd.yawMix && still) {
        why=NONE; mode=ACTIVE; ready=false;
      } else if(cmd.hold || cmd.arm || cmd.v || cmd.yawMix) ready=false;
      return state();
    }
    if(!cmd.hold) return lock(RELEASED);
    bool bad=false;
    for(int j=0;j<2;j++) {
      Pair w=fb.wheel[j];
      if(mag(w.left-out.left)>MAX_ERR || mag(w.right-out.right)>MAX_ERR) bad=true;
    }
    if(bad) {
      if(!tracking) {tracking=true; errorStart=now;}
      if(uint32_t(now-errorStart)>=ERR_MS) return lock(TRACKING);
    } else tracking=false;
    Pair want=mix(cmd.v,cmd.yawMix);
    if(mode==ACTIVE && ((dirL*want.left<0) || (dirR*want.right<0))) mode=STOPPING;
    if(mode==STOPPING || mode==DWELL) want={0,0};
    if(want.left) dirL=signOf(want.left);
    if(want.right) dirR=signOf(want.right);
    advance(want);
    if(out.left) dirL=signOf(out.left);
    if(out.right) dirR=signOf(out.right);
    // Both ramps must have drained, including fractional samples.
    if(empty() && still) {
      if(!quiet) {quiet=true; since=now;}
      if(mode==STOPPING) mode=DWELL;
      if(uint32_t(now-since)>=NEUTRAL) {
        dirL=dirR=0;
        if(mode==DWELL) mode=ACTIVE;
      }
    } else {
      quiet=false;
      if(mode==DWELL) mode=STOPPING;
    }
    return state();
  }
 private:
  Mode mode=IDLE; Reason why=NONE;
  Command cmd={0,0,0,0,false,false};
  Pair out={0,0};
  int dirL=0,dirR=0,idx=0,nonzero=0;
  uint32_t lastSeq=0,lastGood=0,lastTick=0,since=0,errorStart=0;
  bool haveSeq=false,haveTick=false,prevArm=false,ready=false,quiet=false,tracking=false;
  float l=0,r=0,hL[WINDOW],hR[WINDOW];
  void clearFilter(){
    idx=nonzero=dirL=dirR=0; quiet=tracking=false; l=r=0; out={0,0};
    for(int i=0;i<WINDOW;i++) hL[i]=hR[i]=0;
  }
  Result lock(Reason code) {
    if(mode!=FAULT) why=code;
    mode=FAULT; ready=false; clearFilter(); return state();
  }
  bool empty() const { return nonzero==0; }
  void advance(Pair target) {
    // Synchronized rate limiter, then boxcar over 200 ms to round the corners.
    const float dl=target.left-l, dr=target.right-r;
    const float d=fmaxf(fabsf(dl),fabsf(dr));
    const float limit=peak(target)==0 ? 6.f:4.f;
    if(d<=limit){ l=target.left; r=target.right; }
    else { l+=limit*dl/d; r+=limit*dr/d; }
    if(hL[idx]!=0 || hR[idx]!=0) --nonzero;
    hL[idx]=l; hR[idx]=r;
    if(l!=0 || r!=0) ++nonzero;
    idx=(idx+1)%WINDOW;
    float a=0,b=0;
    for(int i=0;i<WINDOW;i++){a+=hL[i]; b+=hR[i];}
    out={nearest(a/WINDOW),nearest(b/WINDOW)};
  }
};
} // namespace iskra
