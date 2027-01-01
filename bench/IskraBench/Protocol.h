#pragma once
#include "Drive.h"

// Optional EFeru USART tank-steering profile, encoded IN MEMORY ONLY.
// This packet format has not been identified on TPK3.0. Nothing is transmitted.
namespace iskra {
struct Report { int16_t leftRpm,rightRpm,centivolts,temp10; };
namespace codec {
inline void put(uint8_t *p,uint16_t v) { p[0]=v&255; p[1]=v>>8; }
inline uint16_t get(const uint8_t *p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
inline int16_t signedWord(const uint8_t *p){
  uint16_t u=get(p); return int16_t(u<32768 ? int32_t(u) : int32_t(u)-65536);
}
inline uint16_t check(const uint8_t *p,int count){
  uint16_t x=0; for(int i=0;i<count;i+=2) x^=get(p+i); return x;
}
inline bool encode(Pair norm,uint8_t (&b)[8]) {
  bool ok=norm.left>=-1000 && norm.left<=1000 && norm.right>=-1000 && norm.right<=1000;
  if(!ok) norm={0,0};
  put(b,0xabcd); put(b+2,uint16_t(norm.left)); put(b+4,uint16_t(norm.right)); put(b+6,check(b,6));
  return ok;
}
inline bool decode(const uint8_t (&b)[18],Report &dst) {
  if(get(b)!=0xabcd || check(b,16)!=get(b+16)) return false;
  dst={signedWord(b+8),signedWord(b+6),signedWord(b+10),signedWord(b+12)};
  return true;
}
class Parser {
  uint8_t buf[18]={}; int count=0;
 public:
  bool push(uint8_t b,Report& out) {
    if(count<18) buf[count++]=b;
    if(count!=18) return false;
    if(decode(buf,out)) {count=0;return true;}
    for(int i=0;i<17;i++) buf[i]=buf[i+1];
    count=17;return false;
  }
};
} // namespace codec
} // namespace iskra
