#include "battery.h"

void battery_init(EvBattery *b, float capacity_kwh, float soc_pct) {
    b->capacity_kwh = capacity_kwh;
    b->soc_pct = soc_pct;
    b->max_accept_a = 32.0f;
}

void battery_absorb(EvBattery *b, float power_kw, float dt_s) {
    if (power_kw <= 0.0f || b->capacity_kwh <= 0.0f) return;
    float d_kwh = power_kw * (dt_s / 3600.0f) * 0.94f; /* rendement ~94 % */
    float d_soc = (d_kwh / b->capacity_kwh) * 100.0f;
    b->soc_pct += d_soc;
    if (b->soc_pct > 100.0f) b->soc_pct = 100.0f;
}

bool battery_full(const EvBattery *b, float target_soc) {
    return b->soc_pct >= target_soc;
}
