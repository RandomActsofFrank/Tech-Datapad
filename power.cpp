#include "power.h"

#include "config.h"

void powerBegin() {
  powerHold(true);
}

void powerHold(bool on) {
#if defined(DP_PWR_HOLD)
  pinMode(DP_PWR_HOLD, OUTPUT);
  digitalWrite(DP_PWR_HOLD, on ? HIGH : LOW);
#else
  (void)on;
#endif
}
