#include "../src/observer.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
int main() {
  unsigned passed=0;
  // Exercise any cable order or polarity, both directions, and timer rollover.
  for (unsigned mask=0; mask<8; ++mask) for (bool rev : {false,true})
    for (uint32_t tick : {0u,0xffffff80u}) {
      uint8_t seq[]={1,5,4,6,2,3};
      Observer s;
      for (int i=0;i<=120;i++){
        unsigned v=seq[rev ? (120-i)%6 : i%6]^mask;
        s.sample(v,tick); s.sample(v,tick+330u); tick+=900;
      }
      assert(s.steps==120 && s.bad==0);
      assert(__builtin_popcount(s.seen)==6);
      assert(s.flips[0]==40&&s.flips[1]==40&&s.flips[2]==40);
      assert(strlen(s.trace)==64);
      ++passed;
    }
  Observer s;
  s.sample(0,0); s.sample(0,250);
  s.sample(7,310); s.sample(7,350); s.sample(0,375); s.sample(0,800);
  assert(s.bad==0 && s.steps==0 && s.stable==0);
  s.sample(3,851); s.sample(3,1101);
  assert(s.bad==1 && s.steps==0);
  s.sample(9,1250); assert(s.stable==3);
  printf("OK %u sequences + glitch, jump, invalid input\n",passed);
}
