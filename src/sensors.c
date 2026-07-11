#include "sensors.h"
#include <stdlib.h>

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void sensors_init(SensorFrame *s) {
    s->voltage_v = 230.0f;
    s->current_a = 0.0f;
    s->power_kw = 0.0f;
    s->temp_c = 28.0f;
    s->soc_pct = 35.0f;
    s->energy_kwh = 0.0f;
    s->cable_locked = false;
    s->vehicle_present = false;
    s->pilot_ready = false;
}

void sensors_plug_in(SensorFrame *s) {
    s->vehicle_present = true;
    s->pilot_ready = true;
    s->cable_locked = true;
    if (s->soc_pct < 5.0f) s->soc_pct = 20.0f + (float)(rand() % 40);
}

void sensors_unplug(SensorFrame *s) {
    s->vehicle_present = false;
    s->pilot_ready = false;
    s->cable_locked = false;
    s->current_a = 0.0f;
    s->power_kw = 0.0f;
}

void sensors_tick(SensorFrame *s, EvseState state, float max_current_a, float dt_s) {
    float noise = ((float)(rand() % 100) - 50.0f) * 0.01f;

    if (state == EVSE_CHARGING && s->vehicle_present && s->pilot_ready) {
        float demand = max_current_a * (0.92f + noise * 0.02f);
        /* Courant baisse près de 100 % SoC (courbe CC-CV simplifiée) */
        if (s->soc_pct > 80.0f) {
            float taper = (100.0f - s->soc_pct) / 20.0f;
            demand *= clampf(taper, 0.15f, 1.0f);
        }
        s->current_a = clampf(demand, 0.0f, max_current_a);
        s->voltage_v = 230.0f + noise * 0.5f;
        s->power_kw = (s->voltage_v * s->current_a) / 1000.0f;
        s->energy_kwh += s->power_kw * (dt_s / 3600.0f);
        /* Équilibre thermique ~28°C + 0.55°C/A (stable même avec dt accéléré) */
        {
            float target_temp = 28.0f + 0.55f * s->current_a + noise * 0.3f;
            float alpha = dt_s / (dt_s + 120.0f);
            s->temp_c += (target_temp - s->temp_c) * alpha;
        }
    } else {
        s->current_a *= 0.5f;
        if (s->current_a < 0.05f) s->current_a = 0.0f;
        s->power_kw = 0.0f;
        {
            float alpha = dt_s / (dt_s + 90.0f);
            s->temp_c += (28.0f - s->temp_c) * alpha;
        }
    }
    s->temp_c = clampf(s->temp_c, 15.0f, 95.0f);
}
