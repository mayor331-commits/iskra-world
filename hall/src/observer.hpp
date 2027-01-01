#pragma once
#include <stdint.h>

// Passive samples for slow manual rotation. Never infers direction from wire colour.
struct Observer {
  uint8_t pending=8, stable=8, seen=0, n=0;
  uint32_t since=0, steps=0, bad=0, flips[3]={};
  char trace[65]={};
  void sample(unsigned code, uint32_t now) {
    if (code>7) return;
    if (pending!=code) { pending=code; since=now; return; }
    if (code==stable || (uint32_t)(now-since)<250) return;
    if (stable<8) {
      uint8_t mask=code ^ stable;
      if ((mask&(mask-1))!=0) ++bad;
      else {
        ++steps;
        for (int k=0;k<3;++k) if ((mask>>k)&1) ++flips[k];
      }
    }
    stable=code;
    seen|=1u<<code;
    if (n<64) { trace[n++]=char('0'+code); trace[n]='\0'; }
  }
};
