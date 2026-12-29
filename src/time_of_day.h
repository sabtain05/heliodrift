#ifndef TIME_OF_DAY_H
#define TIME_OF_DAY_H

#include "types.h"

void TimeOfDayInit(TimeOfDayState *tod);
void TimeOfDayUpdate(TimeOfDayState *tod, float dt);
const char *TimeOfDayPhaseName(TimePhase phase);

#endif
