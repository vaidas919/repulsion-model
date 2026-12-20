CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
LDLIBS  = -lm

all: ladybird genesis life

ladybird: src/model.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

genesis: src/genesis.c
	$(CC) $(CFLAGS) -o $@ $<

life: src/life.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

run: ladybird
	./ladybird

clean:
	rm -f ladybird genesis life

.PHONY: all run clean
