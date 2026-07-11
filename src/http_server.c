#include "http_server.h"
#include "evse.h"
#include "telemetry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef int socklen_t;
#else
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#define SOCKET int
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define closesocket close
#endif

static const char *DASHBOARD_HTML =
"<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"/>"
"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"/>"
"<title>EvChargeTN</title><style>"
"*{box-sizing:border-box}body{margin:0;font-family:Georgia,serif;background:linear-gradient(160deg,#0b1220,#132337 45%,#0f766e);color:#e2e8f0;min-height:100vh}"
"header{padding:1.4rem 1.6rem}.brand{font-size:2rem;margin:0;letter-spacing:-.02em}"
".sub{opacity:.75;margin:.35rem 0 0}main{padding:0 1.6rem 2rem;display:grid;gap:1rem;grid-template-columns:repeat(auto-fit,minmax(240px,1fr))}"
".card{background:rgba(15,23,42,.55);border:1px solid rgba(148,163,184,.25);border-radius:14px;padding:1rem 1.1rem;backdrop-filter:blur(6px)}"
".card h2{margin:0 0 .6rem;font-size:1rem;opacity:.85;font-weight:600}"
".big{font-size:2rem;font-weight:700}.row{display:flex;flex-wrap:wrap;gap:.5rem;margin-top:.8rem}"
"button{border:0;border-radius:10px;padding:.55rem .9rem;font-weight:700;cursor:pointer;background:#14b8a6;color:#042f2e}"
"button.secondary{background:#334155;color:#e2e8f0}button.danger{background:#dc2626;color:#fff}"
".ok{color:#5eead4}.bad{color:#fca5a5}#log{font-family:ui-monospace,Consolas,monospace;font-size:.8rem;white-space:pre-wrap;max-height:180px;overflow:auto}"
"</style></head><body>"
"<header><h1 class=\"brand\">EvChargeTN</h1>"
"<p class=\"sub\">Contrôleur embarqué de recharge VE — télémétrie temps réel</p></header>"
"<main>"
"<div class=\"card\"><h2>État borne</h2><div class=\"big\" id=\"state\">—</div>"
"<div id=\"fault\"></div><div class=\"row\">"
"<button onclick=\"cmd('plug')\">Brancher</button>"
"<button onclick=\"cmd('auth')\">Autoriser</button>"
"<button onclick=\"cmd('start')\">Démarrer</button>"
"<button class=\"secondary\" onclick=\"cmd('pause')\">Pause</button>"
"<button class=\"secondary\" onclick=\"cmd('stop')\">Stop</button>"
"<button class=\"secondary\" onclick=\"cmd('unplug')\">Débrancher</button>"
"<button class=\"danger\" onclick=\"cmd('e-stop')\">Arrêt d'urgence</button>"
"<button class=\"secondary\" onclick=\"cmd('reset')\">Reset défaut</button>"
"</div></div>"
"<div class=\"card\"><h2>Puissance</h2><div class=\"big\" id=\"power\">0 kW</div>"
"<div id=\"elec\">—</div></div>"
"<div class=\"card\"><h2>Batterie</h2><div class=\"big\" id=\"soc\">0%</div>"
"<div id=\"energy\">—</div></div>"
"<div class=\"card\"><h2>Session</h2><div class=\"big\" id=\"cost\">0 TND</div>"
"<div id=\"meta\">—</div></div>"
"<div class=\"card\" style=\"grid-column:1/-1\"><h2>Journal</h2><div id=\"log\"></div></div>"
"</main><script>"
"const log=document.getElementById('log');"
"function line(t){log.textContent=`[${new Date().toLocaleTimeString()}] ${t}\\n`+log.textContent;}"
"async function refresh(){const r=await fetch('/api/status');const j=await r.json();"
"document.getElementById('state').textContent=j.state;"
"document.getElementById('fault').innerHTML=j.fault==='NONE'?'<span class=ok>Aucun défaut</span>:'<span class=bad>Défaut: '+j.fault+'</span>';"
"document.getElementById('power').textContent=j.power_kw.toFixed(2)+' kW';"
"document.getElementById('elec').textContent=j.voltage_v.toFixed(0)+' V · '+j.current_a.toFixed(1)+' A · '+j.temp_c.toFixed(1)+' °C';"
"document.getElementById('soc').textContent=j.soc_pct.toFixed(1)+' %';"
"document.getElementById('energy').textContent=j.energy_kwh.toFixed(3)+' kWh livrés · cible '+j.target_soc+' %';"
"document.getElementById('cost').textContent=j.cost_tnd.toFixed(3)+' TND';"
"document.getElementById('meta').textContent=j.station+' · '+j.session+' · '+j.session_sec+' s';}"
"async function cmd(name){const r=await fetch('/api/cmd/'+name);const j=await r.json();line(name+' → '+(j.ok?'OK':'refusé')+' ['+j.state+']');refresh();}"
"setInterval(async()=>{await fetch('/api/tick');refresh();},800);refresh();"
"</script></body></html>";

static void send_all(SOCKET c, const char *data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(c, data + sent, len - sent, 0);
        if (n <= 0) break;
        sent += n;
    }
}

static void send_response(SOCKET c, int code, const char *ctype, const char *body) {
    char header[512];
    long body_len = body ? (long)strlen(body) : 0;
    const char *status = code == 200 ? "OK" : (code == 404 ? "Not Found" : "Error");
    int hlen = snprintf(header, sizeof(header),
                        "HTTP/1.1 %d %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %ld\r\n"
                        "Access-Control-Allow-Origin: *\r\n"
                        "Connection: close\r\n\r\n",
                        code, status, ctype, body_len);
    send_all(c, header, hlen);
    if (body && body_len > 0) send_all(c, body, (int)body_len);
}

static int handle_cmd(const char *name, EvseController *ctrl, SensorFrame *s, EvBattery *b) {
    (void)b;
    if (strcmp(name, "plug") == 0) return evse_cmd_plug(ctrl, s);
    if (strcmp(name, "auth") == 0) return evse_cmd_authorize(ctrl);
    if (strcmp(name, "start") == 0) return evse_cmd_start(ctrl, s);
    if (strcmp(name, "pause") == 0) return evse_cmd_pause(ctrl);
    if (strcmp(name, "resume") == 0) return evse_cmd_resume(ctrl);
    if (strcmp(name, "stop") == 0) return evse_cmd_stop(ctrl, s);
    if (strcmp(name, "unplug") == 0) return evse_cmd_unplug(ctrl, s);
    if (strcmp(name, "e-stop") == 0) return evse_cmd_emergency(ctrl, s);
    if (strcmp(name, "reset") == 0) return evse_cmd_reset_fault(ctrl, s);
    return 0;
}

static void handle_client(SOCKET client, EvseController *ctrl, SensorFrame *s, EvBattery *b) {
    char buf[2048];
    int n = recv(client, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { closesocket(client); return; }
    buf[n] = '\0';

    char method[8], path[512];
    if (sscanf(buf, "%7s %511s", method, path) != 2) {
        closesocket(client);
        return;
    }

    char json[1024];
    if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        send_response(client, 200, "text/html; charset=utf-8", DASHBOARD_HTML);
    } else if (strcmp(path, "/api/status") == 0) {
        telemetry_json(json, (int)sizeof(json), ctrl, s, b);
        send_response(client, 200, "application/json; charset=utf-8", json);
    } else if (strcmp(path, "/api/tick") == 0) {
        /* Accélération démo : ~45 s de charge par tick UI */
        for (int i = 0; i < 3; i++) evse_tick(ctrl, s, b, 15.0f);
        telemetry_json(json, (int)sizeof(json), ctrl, s, b);
        send_response(client, 200, "application/json; charset=utf-8", json);
    } else if (strncmp(path, "/api/cmd/", 9) == 0) {
        int ok = handle_cmd(path + 9, ctrl, s, b);
        snprintf(json, sizeof(json),
                 "{\"ok\":%s,\"state\":\"%s\",\"fault\":\"%s\"}",
                 ok ? "true" : "false",
                 evse_state_name(ctrl->state),
                 fault_name(ctrl->fault));
        send_response(client, 200, "application/json; charset=utf-8", json);
    } else {
        send_response(client, 404, "text/plain", "Not found");
    }
    closesocket(client);
}

int http_serve(int port, EvseController *c, SensorFrame *s, EvBattery *b) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif
    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        fprintf(stderr, "socket failed\n");
        return 1;
    }
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind failed on port %d\n", port);
        closesocket(server);
        return 1;
    }
    listen(server, 8);
    printf("EvChargeTN dashboard: http://127.0.0.1:%d\n", port);
    printf("API: /api/status  /api/tick  /api/cmd/{plug,auth,start,...}\n");

    for (;;) {
        struct sockaddr_in cli;
        socklen_t clen = sizeof(cli);
        SOCKET client = accept(server, (struct sockaddr *)&cli, &clen);
        if (client == INVALID_SOCKET) continue;
        handle_client(client, c, s, b);
    }
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
