// Iskra 4x4 | bench only. Input and log via Serial. No motor GPIO or motor UART.
#include <Arduino.h>
#include "Bench.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error Select ESP32S3 Dev Module
#endif

void showPoint(const iskra::Point& p) {
  if(p.ms%100) return;
  Serial.printf("%4lu | %4d %4d | %4d %4d | %4d %4d | %s\n",
    (unsigned long)p.ms, p.target.left,p.target.right,p.measured[0].left,
    p.measured[0].right,p.measured[1].left,p.measured[1].right,iskra::modeName(p.mode));
  delay(1);  // let the console drain, independent of model time
}
void suite() {
  Serial.println("\nISKRA 4x4   BENCH 0.1   SIMULATION ONLY   MOTOR OUTPUTS OFF");
  Serial.printf("Flash %lu MiB   PSRAM %lu MiB\n",(unsigned long)(ESP.getFlashChipSize()>>20),
    (unsigned long)(ESP.getPsramSize()>>20));
  int passed=0;
  for(int i=0;i<int(iskra::SCENES);i++) {
    iskra::Scene c=iskra::Scene(i);
    iskra::Summary s=iskra::run(c);
    if(s.ok) passed++;
    Serial.printf("%s  %-22s",s.ok?"PASS":"FAIL",iskra::title(c));
    if(s.faultMs>=0) Serial.printf(" locked at %d ms",s.faultMs);
    if(i==0)Serial.printf(" zero %d ms, reverse at %d ms",s.zeroMs,s.firstReverse);
    Serial.println(); delay(1);
  }
  Serial.printf("RESULT %d/%d   SIMULATION ONLY\n",passed,int(iskra::SCENES));
  Serial.println("T = repeat tests   D = show simulated trip in mm/s");
}
void setup() {
  Serial.begin(115200);
  delay(1500); suite();
}
void loop() {
  if(Serial.available()>0) {
    int c=Serial.read();
    if(c=='t'||c=='T')suite();
    if(c=='d'||c=='D'){
      Serial.println("  ms | set L R   | front L R | rear L R  | mode    (simulated mm/s)");
      iskra::Summary s=iskra::run(iskra::JOURNEY,showPoint);
      Serial.println(s.ok?"TRIP PASS":"TRIP FAIL");
    }
  }
  delay(5);
}
