CC?=gcc
GSL_PATH ?= /lib/x86_64-linux-gnu
CFLAGS = -std=c99 -Wall -Wextra -fPIC -g3 -I$(GSL_PATH)/include
LDFLAGS = -lm -lgsl -lgslcblas -ldl \
	-L$(GSL_PATH)/lib -L$(GSL_PATH)/lib64 \
	-Wl,--rpath=${GSL_PATH}/lib

all: build

build: client server test

format:
	clang-format --style=file -i src/*.[ch] test/*.[ch]

client: client_random1.so client_random2.so

graph.o: src/graph.c src/graph.h
	$(CC) -c -o $@ $< $(CFLAGS)

common.o: src/common.c src/common.h
	$(CC) -c -o $@ $< $(CFLAGS)

client_random1.so: src/player1.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

client_random2.so: src/player2.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

server: src/server.c client
	$(CC) -o server src/server.c $(CFLAGS) $(LDFLAGS) -L. -Wl,--rpath=. ./client_random1.so ./client_random2.so

alltests: test/test_simple.c src/graph.h src/graph.c  src/common.[ch]
	$(CC) -o $@ src/graph.c test/test_simple.c src/common.c $(CFLAGS) -fprofile-arcs -ftest-coverage $(LDFLAGS)

test: alltests

install: server client alltests
	cp server alltests *.so install/

dot:
	for file in *.dot; do \
		dot -Tpdf $$file -o $${file%.dot}.pdf; \
	done

clean:
	@rm -vf *~ src/*~ alltests test/*~ *.o *.so server *.gcno *.gcda *.gcov *.pdf *.dot

.PHONY: client install test clean
