#include "evse.h"
#include "sensors.h"
#include "telemetry.h"
#include "http_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void print_banner(void) {
    printf("========================================\n");
    printf("  EvChargeTN — Recharge VE embarquee C\n");
    printf("  Station simulatee IEC 61851 / J1772\n");
    printf("========================================\n");
}

static void print_help(const char *exe) {
    printf("Usage:\n");
    printf("  %s serve [port]     Dashboard HTTP (defaut 8096)\n", exe);
    printf("  %s sim              Simulation complete d'une session\n", exe);
    printf("  %s status           Snapshot JSON console\n", exe);
    printf("  %s help\n", exe);
}

static void run_sim(EvseController *c, SensorFrame *s, EvBattery *b) {
    printf("\n[SIM] Branchement vehicule...\n");
    evse_cmd_plug(c, s);
    battery_init(b, 55.0f, s->soc_pct);
    printf("[SIM] Etat=%s SoC=%.1f%%\n", evse_state_name(c->state), s->soc_pct);

    evse_cmd_authorize(c);
    printf("[SIM] Autorisation RFID/app OK — session %s\n", c->session_id);

    evse_cmd_start(c, s);
    printf("[SIM] Charge demarree (max %.0f A, cible %.0f%%)\n",
           c->max_current_a, c->target_soc);

    int steps = 0;
    while (c->state == EVSE_CHARGING && steps < 800) {
        evse_tick(c, s, b, 45.0f); /* 45 s accéléré */
        steps++;
        if (steps % 10 == 0) {
            printf("  t=%4us  SoC=%5.1f%%  I=%5.1fA  P=%5.2fkW  E=%5.2fkWh  %.2f TND\n",
                   (unsigned)c->session_sec, s->soc_pct, s->current_a,
                   s->power_kw, s->energy_kwh, c->cost_tnd);
        }
        if (c->state == EVSE_FAULT) {
            printf("[SIM] DEFAUT: %s\n", fault_name(c->fault));
            break;
        }
    }

    if (c->state == EVSE_CHARGING) evse_cmd_stop(c, s);
    printf("\n[SIM] Fin — etat=%s  energie=%.3f kWh  cout=%.3f TND  duree=%us\n",
           evse_state_name(c->state), s->energy_kwh, c->cost_tnd,
           (unsigned)c->session_sec);

    evse_cmd_unplug(c, s);
    printf("[SIM] Cable deverrouille — IDLE\n");
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));
    print_banner();

    EvseController ctrl;
    SensorFrame sensors;
    EvBattery batt;

    evse_init(&ctrl, "TN-EVSE-TUNIS-01");
    evse_set_limits(&ctrl, 32.0f, 90.0f, 0.45f);
    sensors_init(&sensors);
    battery_init(&batt, 55.0f, 35.0f);
    sensors.soc_pct = batt.soc_pct;

    const char *cmd = argc > 1 ? argv[1] : "serve";

    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "-h") == 0) {
        print_help(argv[0]);
        return 0;
    }
    if (strcmp(cmd, "sim") == 0) {
        run_sim(&ctrl, &sensors, &batt);
        return 0;
    }
    if (strcmp(cmd, "status") == 0) {
        char json[1024];
        telemetry_json(json, (int)sizeof(json), &ctrl, &sensors, &batt);
        puts(json);
        return 0;
    }
    if (strcmp(cmd, "serve") == 0) {
        int port = 8096;
        if (argc > 2) port = atoi(argv[2]);
        if (port <= 0) port = 8096;
        return http_serve(port, &ctrl, &sensors, &batt);
    }

    fprintf(stderr, "Commande inconnue: %s\n", cmd);
    print_help(argv[0]);
    return 1;
}
