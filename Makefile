CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -Iinclude
ifeq ($(OS),Windows_NT)
  LDFLAGS = -lws2_32
  BIN = bin/evchargetn.exe
  MKDIR = if not exist
else
  LDFLAGS = -lm
  BIN = bin/evchargetn
endif

SRC = src/main.c src/types.c src/sensors.c src/safety.c src/battery.c src/evse.c src/telemetry.c src/http_server.c
OBJ = $(SRC:src/%.c=build/%.o)

.PHONY: all clean run sim

all: $(BIN)

$(BIN): $(OBJ)
	@mkdir -p bin 2>nul || mkdir -p bin || true
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

build/%.o: src/%.c
	@mkdir -p build 2>nul || mkdir -p build || true
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build bin || rd /s /q build bin 2>nul || true

run: $(BIN)
	./$(BIN) serve 8096

sim: $(BIN)
	./$(BIN) sim
