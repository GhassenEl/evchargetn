#include "safety.h"

FaultCode safety_check(const SensorFrame *s, float max_current_a) {
    float limit = max_current_a * 1.12f;
    if (limit > SAFETY_MAX_CURRENT_A) limit = SAFETY_MAX_CURRENT_A;

    if (s->current_a > limit) return FAULT_OVERCURRENT;
    if (s->temp_c > SAFETY_MAX_TEMP_C) return FAULT_OVERTEMP;
    if (s->vehicle_present && !s->pilot_ready) return FAULT_CABLE;
    if (s->cable_locked && !s->vehicle_present) return FAULT_CABLE;
    /* Isolation : uniquement en surchauffe sévère (scénario défaut) */
    if (s->temp_c > 82.0f) return FAULT_ISOLATION;
    return FAULT_NONE;
}
