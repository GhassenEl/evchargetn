#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "types.h"
#include "battery.h"

int http_serve(int port, EvseController *c, SensorFrame *s, EvBattery *b);

#endif
