# Driver do coprocessador grafico + aplicacoes executadas no HPS (ARM/Linux).
# Na DE1-SoC: make e make doom. No PC, use um cross-compilador ARM.

CC       ?= gcc
CFLAGS   ?= -O2 -Wall -Wextra -std=gnu11
LDFLAGS  ?= -no-pie
LDLIBS   ?= -lrt
INC      := -Iinclude

# Aplicacao existente (estrelas), mantida como teste de regressao do driver.
OBJ      := build/main.o build/app.o build/game.o build/input.o build/acel.o build/api.o
BIN      := estrelas

# Doom: usa a mesma API Assembly e a mesma camada evdev do driver.
DOOM_OBJ := build/doom_main.o build/doom_input.o build/doom_api.o
DOOM_BIN := doom_game

.PHONY: all doom doom-check doom-test clean

all: $(BIN)

doom: $(DOOM_BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

$(DOOM_BIN): $(DOOM_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(DOOM_OBJ) -lm $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

# api.S usa o pre-processador do compilador C (extensao .S maiuscula).
build/api.o: src/asm/api.S | build
	$(CC) $(INC) -c $< -o $@

build/doom_main.o: doom/Doom.c doom/basis.h doom/config.h doom/COPROC/COPROC.h | build
	$(CC) $(CFLAGS) $(INC) -Idoom -c $< -o $@

build/doom_input.o: src/input.c include/input.h | build
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

build/doom_api.o: src/asm/api.S include/hps_0.h | build
	$(CC) $(INC) -c $< -o $@

# Verifica a sintaxe C no computador de desenvolvimento sem tentar executar
# MMIO ou montar o Assembly ARM com o compilador host.
doom-check:
	$(CC) $(CFLAGS) $(INC) -Idoom -fsyntax-only doom/Doom.c
	$(CC) $(CFLAGS) $(INC) -fsyntax-only src/input.c

doom-test: | build
	$(CC) $(CFLAGS) $(INC) doom/tests/input_test.c src/input.c -o build/doom_input_test
	./build/doom_input_test
	$(CC) $(CFLAGS) -Wno-unused-function $(INC) -Idoom doom/tests/backend_test.c -o build/doom_backend_test
	./build/doom_backend_test

build:
	mkdir -p build

clean:
	rm -rf build $(BIN) $(DOOM_BIN)
