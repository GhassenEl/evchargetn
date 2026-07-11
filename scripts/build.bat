@echo off
setlocal
cd /d "%~dp0\.."
if not exist build mkdir build
if not exist bin mkdir bin
set CFLAGS=-std=c11 -Wall -Wextra -O2 -Iinclude
set SRC=src\main.c src\types.c src\sensors.c src\safety.c src\battery.c src\evse.c src\telemetry.c src\http_server.c
gcc %CFLAGS% %SRC% -o bin\evchargetn.exe -lws2_32
if errorlevel 1 (
  echo Build FAILED
  exit /b 1
)
echo Build OK: bin\evchargetn.exe
endlocal
