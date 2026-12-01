# Makefile EcoBots
# make            : version console (ecobots)
# make graphique  : version graphique raylib (ecobots_graphique)
#                   raylib doit etre dans raylib/include et raylib/lib
#                   (voir installer_raylib.bat sous Windows)
# make test       : compile et lance les tests du module simulation
# make clean      : supprime les fichiers compiles

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -pedantic -g
SRC     = src/main.c src/simulation.c src/affichage.c src/console.c
SRC_G   = src/main_graphique.c src/simulation.c src/affichage_graphique.c
EXEC    = ecobots
RAYLIB  = raylib

ifeq ($(OS),Windows_NT)
  LIBS_G = -lraylib -lopengl32 -lgdi32 -lwinmm
else
  LIBS_G = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: $(EXEC)

$(EXEC): $(SRC) src/simulation.h src/affichage.h src/console.h
	$(CC) $(CFLAGS) -o $@ $(SRC)

graphique: $(SRC_G) src/simulation.h src/affichage_graphique.h
	$(CC) -Wall -Wextra -std=c99 -g -I$(RAYLIB)/include -o ecobots_graphique $(SRC_G) -L$(RAYLIB)/lib $(LIBS_G)

tests_simulation: tests/tests_simulation.c src/simulation.c src/simulation.h
	$(CC) $(CFLAGS) -o $@ tests/tests_simulation.c src/simulation.c

test: tests_simulation
	./tests_simulation

clean:
	rm -f $(EXEC) $(EXEC).exe ecobots_graphique ecobots_graphique.exe tests_simulation tests_simulation.exe

.PHONY: all graphique test clean
