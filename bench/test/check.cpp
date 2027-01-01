#include "../IskraBench/Bench.h"
#include <cassert>
#include <cstdio>
using namespace iskra;

struct Rig {
  Drive d; Observation ob={}; uint32_t t=0, seq=0;
  Result send(int v=0,int y=0,bool hold=true,bool arm=false,bool repeat=false) {
    t+=10;if(!repeat)++seq;
    ob.stamp[0]=ob.stamp[1]=t;ob.valid[0]=ob.valid[1]=true;
    return d.step(t,{v,y,seq,t,hold,arm},ob);
  }
  void arm(){
    send(0,0,false);
    Result state=send(0,0,true,true);
    assert(state.mode==ACTIVE && !peak(state.target));
  }
};
int main() {
  for(int i=0;i<SCENES;++i)assert(run(Scene(i),nullptr,0xfffffa00U).ok);
  puts("PASS  all 11 scenarios across 32-bit clock rollover");
  for(int v=-600;v<=600;++v)for(int y=-600;y<=600;++y){
    Pair p=Drive::mix(v,y), mirror=Drive::mix(v,-y), neg=Drive::mix(-v,-y);
    assert(peak(p)<=600 && p.left==mirror.right && p.right==mirror.left);
    assert(p.left==-neg.left && p.right==-neg.right);
    assert(v+y==0 ? p.left==0 : (p.left==0 || signOf(p.left)==signOf(v+y)));
    assert(v-y==0 ? p.right==0 : (p.right==0 || signOf(p.right)==signOf(v-y)));
  }
  puts("PASS  1442401 input pairs, cap and symmetry");
  { Rig r;
    for(int i=0;i<10;i++)assert(r.send(500,0,true,true).mode==IDLE);
    assert(r.send(0,0,true,true).mode==IDLE);
    r.arm();r.ob.stop=true;assert(r.send().reason==ESTOP);
    r.ob.stop=false;assert(r.send(0,0,true,true).mode==FAULT);
    assert(r.send(300).mode==FAULT);r.arm();
    assert(r.send(601).reason==BAD_COMMAND);
    r.arm();r.t+=30;assert(r.send().reason==TIMING);
    r.arm();assert(r.send(100,0,true,false,true).mode==ACTIVE);
    for(int i=0;i<23;i++)assert(r.send(100,0,true,false,true).mode==ACTIVE);
    assert(r.send(100,0,true,false,true).reason==COMMAND_LOST);
    r.arm();r.ob.wheel[0].left=6000;assert(r.send().reason==TRACKING);
  }
  puts("PASS  arming, estop, re-arm, invalid input, missed tick, duplicate packets, invalid feedback");
  { Rig r;r.seq=0xfffffff0u;r.arm();
    for(int i=0;i<40;++i)r.send(100);
    for(int j=0;j<120;j++){
      if(j==40)r.ob.wheel[1].right=85; // one wheel still rolling
      Result p=r.send(-100);
      assert(p.target.left>=0 && p.target.right>=0);
    }
    r.ob.wheel[1].right=0;
    for(int i=0;i<20;i++)assert(!peak(r.send(-100).target));
    for(int i=0;i<80;i++)r.send(-100);
    assert(r.d.state().target.right==-100);
  }
  puts("PASS  sequence wrap and delayed fourth wheel hold reversal");
  { Rig r;r.arm();
    r.send(50);
    for(int i=0;i<30;i++)assert(r.send(-50).target.left>=0);
    for(int i=0;i<80;i++)r.send(-50);
    assert(r.d.state().target.left==-50);
  }
  puts("PASS  early reversal during fractional filter startup");
  { Rig r;r.arm();
    for(int i=0;i<80;i++)r.send(100);
    int bothZero=0;bool reversed=false;for(int i=0;i<160;i++) {
      Result p=r.send(100,200); r.ob.wheel[0]=r.ob.wheel[1]=p.target; if(!peak(p.target)) ++bothZero;
      if(p.target.right<0) {assert(bothZero>=20);reversed=true;}
    }
    assert(reversed && r.d.state().target.right==-100 && r.d.state().target.left==300);
  }
  puts("PASS  transition from forward to opposite side requests");
  { uint8_t b[8];
    assert(codec::encode({150,-250},b));
    const uint8_t expected[8]={0xcd,0xab,0x96,0x00,0x06,0xff,0x5d,0x54};
    for(int i=0;i<8;++i)assert(b[i]==expected[i]);
    assert(!codec::encode({1001,0},b));
    assert(!codec::get(b+2)&&!codec::get(b+4));
    uint8_t rx[18]={0xcd,0xab,0x01,0,0xff,0xff,0xfe,0xff,3,0,0x10,0x0e,0xec,0xff,0,0,0,0};
    codec::put(rx+16,codec::check(rx,16));
    Report o={};assert(codec::decode(rx,o) && o.leftRpm==3 && o.rightRpm==-2 && o.centivolts==3600 && o.temp10==-20);
    for(int bit=0;bit<144;++bit){
      rx[bit/8]^=1u<<(bit%8);assert(!codec::decode(rx,o));rx[bit/8]^=1u<<(bit%8);
    }
    codec::Parser parser;int n=0;
    for(int i=0;i<15;i++)n+=parser.push(rx[i],o);
    for(int i=0;i<18;i++)n+=parser.push(rx[i],o);
    assert(n==1);
  }
  puts("PASS  USART encoding, negative speed, 144 single-bit errors, recovery after truncation");
}
