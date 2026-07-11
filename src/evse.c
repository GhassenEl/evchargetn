#include "evse.h"
#include "sensors.h"
#include "safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static void new_session_id(EvseController *c) {
    snprintf(c->session_id, sizeof(c->session_id), "SES-%u",
             (unsigned)(time(NULL) % 1000000u));
}

void evse_init(EvseController *c, const char *station_id) {
    memset(c, 0, sizeof(*c));
    c->state = EVSE_IDLE;
    c->fault = FAULT_NONE;
    c->max_current_a = 32.0f;
    c->target_soc = 90.0f;
    c->price_tnd_kwh = 0.45f;
    snprintf(c->station_id, sizeof(c->station_id), "%s",
             station_id ? station_id : "TN-EVSE-01");
    c->session_id[0] = '-';
    c->session_id[1] = '\0';
}

void evse_set_limits(EvseController *c, float max_a, float target_soc, float price_tnd) {
    if (max_a > 0.0f) c->max_current_a = max_a;
    if (target_soc > 0.0f) c->target_soc = target_soc;
    if (price_tnd > 0.0f) c->price_tnd_kwh = price_tnd;
}

bool evse_cmd_plug(EvseController *c, SensorFrame *s) {
    if (c->state != EVSE_IDLE && c->state != EVSE_COMPLETE) return false;
    sensors_plug_in(s);
    c->state = EVSE_CONNECTED;
    c->fault = FAULT_NONE;
    c->session_sec = 0;
    s->energy_kwh = 0.0f;
    c->cost_tnd = 0.0f;
    return true;
}

bool evse_cmd_authorize(EvseController *c) {
    if (c->state != EVSE_CONNECTED) return false;
    new_session_id(c);
    c->state = EVSE_AUTHORIZED;
    return true;
}

bool evse_cmd_start(EvseController *c, SensorFrame *s) {
    if (c->state != EVSE_AUTHORIZED && c->state != EVSE_PAUSED) return false;
    if (!s->vehicle_present || !s->pilot_ready) return false;
    c->state = EVSE_CHARGING;
    return true;
}

bool evse_cmd_pause(EvseController *c) {
    if (c->state != EVSE_CHARGING) return false;
    c->state = EVSE_PAUSED;
    return true;
}

bool evse_cmd_resume(EvseController *c) {
    if (c->state != EVSE_PAUSED) return false;
    c->state = EVSE_CHARGING;
    return true;
}

bool evse_cmd_stop(EvseController *c, SensorFrame *s) {
    (void)s;
    if (c->state != EVSE_CHARGING && c->state != EVSE_PAUSED &&
        c->state != EVSE_AUTHORIZED)
        return false;
    c->state = EVSE_COMPLETE;
    return true;
}

bool evse_cmd_unplug(EvseController *c, SensorFrame *s) {
    if (c->state == EVSE_CHARGING) return false;
    sensors_unplug(s);
    c->state = EVSE_IDLE;
    c->fault = FAULT_NONE;
    return true;
}

bool evse_cmd_emergency(EvseController *c, SensorFrame *s) {
    c->state = EVSE_FAULT;
    c->fault = FAULT_EMERGENCY;
    s->current_a = 0.0f;
    s->power_kw = 0.0f;
    return true;
}

bool evse_cmd_reset_fault(EvseController *c, SensorFrame *s) {
    if (c->state != EVSE_FAULT) return false;
    s->current_a = 0.0f;
    s->power_kw = 0.0f;
    if (s->vehicle_present) {
        c->state = EVSE_CONNECTED;
    } else {
        c->state = EVSE_IDLE;
        sensors_unplug(s);
    }
    c->fault = FAULT_NONE;
    return true;
}

void evse_tick(EvseController *c, SensorFrame *s, EvBattery *batt, float dt_s) {
    if (dt_s <= 0.0f) dt_s = 0.1f;

    if (c->state == EVSE_CHARGING) {
        float accept = batt->max_accept_a;
        float limit = c->max_current_a < accept ? c->max_current_a : accept;
        sensors_tick(s, c->state, limit, dt_s);
        battery_absorb(batt, s->power_kw, dt_s);
        s->soc_pct = batt->soc_pct;
        c->session_sec += (uint32_t)(dt_s + 0.5f);
        c->cost_tnd = s->energy_kwh * c->price_tnd_kwh;

        FaultCode f = safety_check(s, c->max_current_a);
        if (f != FAULT_NONE) {
            c->state = EVSE_FAULT;
            c->fault = f;
            s->current_a = 0.0f;
            s->power_kw = 0.0f;
            return;
        }
        if (battery_full(batt, c->target_soc)) {
            c->state = EVSE_COMPLETE;
            s->current_a = 0.0f;
            s->power_kw = 0.0f;
        }
    } else {
        sensors_tick(s, c->state, 0.0f, dt_s);
        s->soc_pct = batt->soc_pct;
    }
    c->tick_ms += (uint32_t)(dt_s * 1000.0f);
}
