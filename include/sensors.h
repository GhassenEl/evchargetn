#ifndef SENSORS_H
#define SENSORS_H

#include "types.h"

/* Simulation ADC / GPIO — remplacer par drivers HAL sur MCU réel */
void sensors_init(SensorFrame *s);
void sensors_plug_in(SensorFrame *s);
void sensors_unplug(SensorFrame *s);
void sensors_tick(SensorFrame *s, EvseState state, float max_current_a, float dt_s);

#endif
