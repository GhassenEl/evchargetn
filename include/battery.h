#ifndef BATTERY_H
#define BATTERY_H

#include "types.h"

typedef struct {
    float capacity_kwh;
    float soc_pct;
    float max_accept_a;
} EvBattery;

void battery_init(EvBattery *b, float capacity_kwh, float soc_pct);
void battery_absorb(EvBattery *b, float power_kw, float dt_s);
bool battery_full(const EvBattery *b, float target_soc);

#endif
