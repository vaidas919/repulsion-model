CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
LDLIBS  = -lm

ladybird: src/model.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

run: ladybird
	./ladybird

clean:
	rm -f ladybird

.PHONY: run clean
