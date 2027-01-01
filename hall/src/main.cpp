#include <Arduino.h>
#include "observer.hpp"
#if !ARDUINO_USB_MODE || !ARDUINO_USB_CDC_ON_BOOT
#error Requires native ESP32-S3 USB Serial/JTAG
#endif
static Observer obs;
static bool capturing=false, weakPulls=false;
static uint8_t levels() {
  return (digitalRead(4)?1:0)|(digitalRead(5)?2:0)|(digitalRead(6)?4:0);
}
static void configureInputs(bool pull) {
  for (int pin=4; pin<=6; ++pin) pinMode(pin, pull ? INPUT_PULLUP : INPUT);
  weakPulls=pull;
}
static void stopCapture() {
  capturing=false;
  if (weakPulls) configureInputs(false);
}
static uint32_t started, previous, maxGap, lastYield;
static char line[12];
static unsigned count=0;
static bool discard=false;

static void status() {
  Serial.printf("{\"fw\":\"iskra-hall2\",\"armed\":false,\"capture\":%u,\"pull\":%u,\"pins\":%u,\"state\":%u,\"seen\":%u,\"steps\":%lu,\"jumps\":%lu,\"flips\":[%lu,%lu,%lu],\"gap_us\":%lu,\"first64\":\"%s\"}\n",
    (unsigned)capturing,(unsigned)weakPulls,(unsigned)levels(),(unsigned)obs.stable,(unsigned)obs.seen,
    (unsigned long)obs.steps,(unsigned long)obs.bad,(unsigned long)obs.flips[0],
    (unsigned long)obs.flips[1],(unsigned long)obs.flips[2],(unsigned long)maxGap,obs.trace);
}

void setup(){
  configureInputs(false);
  Serial.begin(115200);
}
void loop(){
  if (capturing) {
    uint32_t now=micros();
    uint32_t gap=now-previous;
    if (gap>maxGap) maxGap=gap;
    previous=now;
    obs.sample(levels(),now);
    if ((uint32_t)(now-started)>=60000000u) stopCapture();
  }
  if (Serial.available()>0) {
    int c=Serial.read();
    if (c=='\n') {
      line[count]='\0';
      const bool hand=!discard && !strcmp(line,"HAND");
      if (!discard && (hand || !strcmp(line,"CAPTURE")) && !capturing) {
        configureInputs(hand);
        delay(4);
        obs=Observer{}; maxGap=0; started=previous=lastYield=micros(); capturing=true;
      } else if (discard || strcmp(line,"STATUS")) stopCapture();
      count=0; discard=false; status();
    } else if (c>=0) {
      if (c<'A'||c>'Z'||count>=sizeof(line)-1) discard=true;
      else if (!discard) line[count++]=char(c);
    }
  }
  if (!capturing || (uint32_t)(micros()-lastYield)>=4000u) {
    delay(1); lastYield=micros();
  } else delayMicroseconds(60);
}
