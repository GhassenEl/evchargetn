#ifndef EVSE_H
#define EVSE_H

#include "types.h"
#include "battery.h"

void evse_init(EvseController *c, const char *station_id);
void evse_set_limits(EvseController *c, float max_a, float target_soc, float price_tnd);

/* Commandes opérateur / bouton / RFID */
bool evse_cmd_plug(EvseController *c, SensorFrame *s);
bool evse_cmd_authorize(EvseController *c);
bool evse_cmd_start(EvseController *c, SensorFrame *s);
bool evse_cmd_pause(EvseController *c);
bool evse_cmd_resume(EvseController *c);
bool evse_cmd_stop(EvseController *c, SensorFrame *s);
bool evse_cmd_unplug(EvseController *c, SensorFrame *s);
bool evse_cmd_emergency(EvseController *c, SensorFrame *s);
bool evse_cmd_reset_fault(EvseController *c, SensorFrame *s);

/* Boucle embarquée — à appeler périodiquement (ex. 100–500 ms) */
void evse_tick(EvseController *c, SensorFrame *s, EvBattery *batt, float dt_s);

#endif
