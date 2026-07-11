#ifndef SAFETY_H
#define SAFETY_H

#include "types.h"

#define SAFETY_MAX_TEMP_C      75.0f
#define SAFETY_MAX_CURRENT_A   48.0f
#define SAFETY_ISOLATION_MOHM  0.5f

FaultCode safety_check(const SensorFrame *s, float max_current_a);

#endif
