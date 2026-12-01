# Makefile EcoBots
# make        : compile le programme (ecobots)
# make test   : compile et lance les tests du module simulation
# make clean  : supprime les fichiers compiles

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -pedantic -g
SRC     = src/main.c src/simulation.c src/affichage.c src/console.c
EXEC    = ecobots

all: $(EXEC)

$(EXEC): $(SRC) src/simulation.h src/affichage.h src/console.h
	$(CC) $(CFLAGS) -o $@ $(SRC)

tests_simulation: tests/tests_simulation.c src/simulation.c src/simulation.h
	$(CC) $(CFLAGS) -o $@ tests/tests_simulation.c src/simulation.c

test: tests_simulation
	./tests_simulation

clean:
	rm -f $(EXEC) $(EXEC).exe tests_simulation tests_simulation.exe

.PHONY: all test clean
