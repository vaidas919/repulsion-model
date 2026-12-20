CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
LDLIBS  = -lm

test_unit: tests/test_unit.c src/unit.c src/unit.h
	$(CC) $(CFLAGS) -o $@ tests/test_unit.c src/unit.c $(LDLIBS)

test: test_unit
	./test_unit

clean:
	rm -f test_unit

.PHONY: test clean
