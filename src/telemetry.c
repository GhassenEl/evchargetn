#include "telemetry.h"
#include <stdio.h>

int telemetry_json(char *buf, int buflen,
                   const EvseController *c,
                   const SensorFrame *s,
                   const EvBattery *b) {
    return snprintf(buf, (size_t)buflen,
        "{"
        "\"station\":\"%s\","
        "\"session\":\"%s\","
        "\"state\":\"%s\","
        "\"fault\":\"%s\","
        "\"voltage_v\":%.1f,"
        "\"current_a\":%.2f,"
        "\"power_kw\":%.2f,"
        "\"temp_c\":%.1f,"
        "\"soc_pct\":%.1f,"
        "\"energy_kwh\":%.3f,"
        "\"cost_tnd\":%.3f,"
        "\"session_sec\":%u,"
        "\"max_current_a\":%.1f,"
        "\"target_soc\":%.1f,"
        "\"capacity_kwh\":%.1f,"
        "\"cable_locked\":%s,"
        "\"vehicle_present\":%s"
        "}",
        c->station_id,
        c->session_id,
        evse_state_name(c->state),
        fault_name(c->fault),
        s->voltage_v,
        s->current_a,
        s->power_kw,
        s->temp_c,
        s->soc_pct,
        s->energy_kwh,
        c->cost_tnd,
        (unsigned)c->session_sec,
        c->max_current_a,
        c->target_soc,
        b->capacity_kwh,
        s->cable_locked ? "true" : "false",
        s->vehicle_present ? "true" : "false");
}
