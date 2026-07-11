# EvChargeTN — Recharge VE embarquée (C)

Contrôleur de **borne de recharge pour véhicules électriques** en **langage C** (embarqué simulé), inspiré **IEC 61851 / SAE J1772**.

## Fonctionnalités

- Machine d’états : `IDLE → CONNECTED → AUTHORIZED → CHARGING → PAUSED/COMPLETE/FAULT`
- Capteurs simulés : tension, courant, puissance, température, SoC, verrouillage câble
- Sécurité : surintensité, surtempérature, isolation, arrêt d’urgence
- Batterie VE (capacité, absorption CC-CV simplifiée, cible SoC)
- Session : kWh, durée, coût (TND)
- **Dashboard HTTP** + API JSON
- Mode **CLI** `sim` pour une session complète en console

## Build

```bat
scripts\build.bat
```

ou :

```bash
make
```

## Lancer

```bat
bin\evchargetn.exe serve 8096
bin\evchargetn.exe sim
bin\evchargetn.exe status
```

Dashboard : http://127.0.0.1:8096

### API

| Route | Rôle |
|-------|------|
| `GET /api/status` | Télémétrie JSON |
| `GET /api/tick` | Avance la simulation |
| `GET /api/cmd/plug` | Brancher |
| `GET /api/cmd/auth` | Autoriser |
| `GET /api/cmd/start` | Démarrer charge |
| `GET /api/cmd/pause` | Pause |
| `GET /api/cmd/stop` | Stop |
| `GET /api/cmd/unplug` | Débrancher |
| `GET /api/cmd/e-stop` | Arrêt d’urgence |
| `GET /api/cmd/reset` | Reset défaut |

## Architecture MCU

Sur un vrai microcontrôleur, remplacer `sensors.c` par des drivers HAL (ADC courant/tension, GPIO CP/PP, contacteur, RFID). La FSM `evse.c` et `safety.c` restent portables.

```
include/   types, evse, sensors, safety, battery, telemetry
src/       implémentation + HTTP dashboard
```

## Licence

MIT
