CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
LDLIBS  = -lm

all: ladybird genesis life

ladybird: src/model.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

genesis: src/genesis.c
	$(CC) $(CFLAGS) -o $@ $<

life: src/life.c src/unit.c src/unit.h
	$(CC) $(CFLAGS) -o $@ src/life.c src/unit.c $(LDLIBS)

test_unit: tests/test_unit.c src/unit.c src/unit.h
	$(CC) $(CFLAGS) -o $@ tests/test_unit.c src/unit.c $(LDLIBS)

test: test_unit
	./test_unit

run: ladybird
	./ladybird

clean:
	rm -f ladybird genesis life test_unit

.PHONY: all run test clean
