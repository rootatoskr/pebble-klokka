MODULES = ../src/c/modules
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -I$(MODULES)
SRC = $(wildcard $(MODULES)/*_core.c)
HEADERS = $(wildcard $(MODULES)/*_core.h)
TESTS = $(wildcard test_*.c)

.PHONY: test clean

test: build/run_tests
	./build/run_tests

build/run_tests: $(TESTS) $(wildcard *.h) $(SRC) $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(TESTS) $(SRC) -lm

clean:
	rm -rf build
