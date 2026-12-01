<<<<<<< HEAD
# Estrutura esperada (a do repositorio):
#   driver/Makefile
#   driver/include/   hps_0.h cop_api.h compat_linux.h input.h acel.h game.h app.h
#                     maze.h pac_assets.h pac_core.h pac_input.h pac_game.h ghost.h levels.h
#                     game_render.h game_app.h perf.h   (pac_render.h pac_app.h: marco 1, usados no teste e2e)
#   driver/src/       main.c app.c game.c acel.c input.c
#                     pac_main.c game_app.c game_render.c pac_game.c ghost.c levels.c pac_core.c pac_input.c
#                     maze.c perf.c pac_assets_data.c   (pac_render.c pac_app.c: marco 1)
#   driver/src/asm/   api.S
#   driver/assets/    maze.txt             (fonte do labirinto)
#   driver/tools/     gen_pac_assets.py    (gera pac_assets.h e pac_assets_data.c)
#   driver/tests/     test_*.c  run_host_tests.sh
#
# Alvos:  make            compila estrelas (jogo de demonstracao) e pacman
#         make assets     regenera os dados graficos a partir de assets/maze.txt
#         make test       roda os testes de logica no host (precisa de gcc nativo)
# Compile na propria DE1-SoC (gcc nativo) ou use CC=arm-linux-gnueabihf-gcc.
=======
# Compilacao do Pac-Man para Linux/DE1-SoC.
# Na placa, use o gcc nativo. Para cross-compilacao, informe CC na chamada do make.
>>>>>>> 6c1061ff7b0eaf3f262385d400209c7fa016e4e3

CC       ?= gcc
CFLAGS   ?= -O2 -Wall -Wextra -std=gnu99
CPPFLAGS += -Iinclude
LDFLAGS  += -no-pie
LDLIBS   += -lrt

<<<<<<< HEAD
COMMON  := build/input.o build/api.o
EST_OBJ := build/main.o build/app.o build/game.o build/acel.o $(COMMON)
PAC_OBJ := build/pac_main.o build/game_app.o build/game_render.o build/pac_game.o build/ghost.o build/levels.o \
           build/pac_core.o build/pac_input.o build/maze.o build/perf.o build/pac_assets_data.o build/acel.o $(COMMON)
=======
BIN      := pacman

PAC_OBJS := \
	build/pac_main.o \
	build/pac_app.o \
	build/pac_core.o \
	build/pac_input.o \
	build/pac_render.o \
	build/pac_assets_data.o \
	build/maze.o \
	build/perf.o \
	build/input.o \
	build/api.o

.PHONY: all clean
>>>>>>> 6c1061ff7b0eaf3f262385d400209c7fa016e4e3

all: estrelas pacman

<<<<<<< HEAD
estrelas: $(EST_OBJ)
	$(CC) $(CFLAGS) -no-pie -o $@ $(EST_OBJ)

pacman: $(PAC_OBJ)
	$(CC) $(CFLAGS) -no-pie -o $@ $(PAC_OBJ)
=======
$(BIN): $(PAC_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)
>>>>>>> 6c1061ff7b0eaf3f262385d400209c7fa016e4e3

build/%.o: src/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# api.S usa o pre-processador do compilador C.
build/api.o: src/asm/api.S | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Dados graficos gerados (arte provisoria). Os arquivos gerados ficam versionados.
assets: assets/maze.txt tools/gen_pac_assets.py
	mkdir -p build/gen
	python3 tools/gen_pac_assets.py --maze assets/maze.txt --out-dir build/gen
	cp build/gen/pac_assets.h include/pac_assets.h
	cp build/gen/pac_assets_data.c src/pac_assets_data.c

test:
	sh tests/run_host_tests.sh

build:
	mkdir -p $@

clean:
<<<<<<< HEAD
	rm -rf build estrelas pacman

.PHONY: all assets test clean
=======
	rm -rf build $(BIN)
>>>>>>> 6c1061ff7b0eaf3f262385d400209c7fa016e4e3
