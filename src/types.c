#include "types.h"

const char *evse_state_name(EvseState s) {
    switch (s) {
        case EVSE_IDLE: return "IDLE";
        case EVSE_CONNECTED: return "CONNECTED";
        case EVSE_AUTHORIZED: return "AUTHORIZED";
        case EVSE_CHARGING: return "CHARGING";
        case EVSE_PAUSED: return "PAUSED";
        case EVSE_COMPLETE: return "COMPLETE";
        case EVSE_FAULT: return "FAULT";
        default: return "UNKNOWN";
    }
}

const char *fault_name(FaultCode f) {
    switch (f) {
        case FAULT_NONE: return "NONE";
        case FAULT_OVERCURRENT: return "OVERCURRENT";
        case FAULT_OVERTEMP: return "OVERTEMP";
        case FAULT_ISOLATION: return "ISOLATION";
        case FAULT_CABLE: return "CABLE";
        case FAULT_EMERGENCY: return "EMERGENCY";
        default: return "UNKNOWN";
    }
}
