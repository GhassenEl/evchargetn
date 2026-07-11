#ifndef EVSE_TYPES_H
#define EVSE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* États inspirés IEC 61851 / SAE J1772 (simplifié pour MCU) */
typedef enum {
    EVSE_IDLE = 0,
    EVSE_CONNECTED,
    EVSE_AUTHORIZED,
    EVSE_CHARGING,
    EVSE_PAUSED,
    EVSE_COMPLETE,
    EVSE_FAULT
} EvseState;

typedef enum {
    FAULT_NONE = 0,
    FAULT_OVERCURRENT,
    FAULT_OVERTEMP,
    FAULT_ISOLATION,
    FAULT_CABLE,
    FAULT_EMERGENCY
} FaultCode;

typedef struct {
    float voltage_v;       /* V AC côté borne */
    float current_a;       /* A mesuré */
    float power_kw;        /* kW */
    float temp_c;          /* température contacteur / câble */
    float soc_pct;         /* état de charge véhicule */
    float energy_kwh;      /* énergie livrée session */
    bool  cable_locked;
    bool  vehicle_present;
    bool  pilot_ready;     /* CP prêt */
} SensorFrame;

typedef struct {
    EvseState state;
    FaultCode fault;
    float     max_current_a;   /* limite borne (A) */
    float     target_soc;      /* stop auto */
    float     price_tnd_kwh;
    float     cost_tnd;
    uint32_t  session_sec;
    uint32_t  tick_ms;
    char      station_id[24];
    char      session_id[24];
} EvseController;

const char *evse_state_name(EvseState s);
const char *fault_name(FaultCode f);

#endif
