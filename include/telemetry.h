#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "types.h"
#include "battery.h"

/* Snapshot JSON pour dashboard / UART debug */
int telemetry_json(char *buf, int buflen,
                   const EvseController *c,
                   const SensorFrame *s,
                   const EvBattery *b);

#endif
