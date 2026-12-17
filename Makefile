CC ?= cc
CFLAGS ?= -O2 -std=c17 -Wall -Wextra -Werror -pthread
LDFLAGS ?= -lm -pthread

all: ci_mde_bench

ci_mde_bench: ci_mde_bench.c
	$(CC) $(CFLAGS) ci_mde_bench.c -o ci_mde_bench $(LDFLAGS)

test: ci_mde_bench
	./ci_mde_bench

clean:
	rm -f ci_mde_bench ci_mde_bench.exe ci_mde_bench.obj

.PHONY: all test clean
