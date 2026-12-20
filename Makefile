CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
LDLIBS  = -lm

all: ladybird genesis

ladybird: src/model.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

genesis: src/genesis.c
	$(CC) $(CFLAGS) -o $@ $<

run: ladybird
	./ladybird

clean:
	rm -f ladybird genesis

.PHONY: all run clean
