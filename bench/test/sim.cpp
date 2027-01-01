#include "../IskraBench/Bench.h"
#include <stdio.h>
using namespace iskra;
static FILE* csv;
void record(const Point &r) {
  fprintf(csv,"%lu,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s\n",(unsigned long)r.ms,r.request.left,
          r.request.right,r.target.left,r.target.right,r.measured[0].left,r.measured[0].right,
          r.measured[1].left,r.measured[1].right,modeName(r.mode),reasonName(r.why));
}
int main() {
  csv=fopen("trip.csv","w");
  if(!csv) return 2;
  fprintf(csv,"time_ms,request_L,request_R,target_L,target_R,sim_FL,sim_FR,sim_RL,sim_RR,mode,event\n");
  int ok=0;
  for(int i=0;i<SCENES;i++) {
    Scene c=Scene(i); Summary s=run(c,i==0?record:nullptr);
    printf("%s %-22s maxStep=%d reverseMs=%d zeroMs=%d lockMs=%d\n",s.ok?"PASS":"FAIL",title(c),
           s.maxStep,s.firstReverse,s.zeroMs,s.faultMs);
    if(s.ok) ++ok;
  }
  fclose(csv);printf("RESULT %d/%d   SIMULATION ONLY\n",ok,int(SCENES));
  return ok==SCENES ? 0:1;
}
