CC ?= gcc
GSL_PATH ?= /lib/x86_64-linux-gnu
CFLAGS = -std=c99 -Wall -Wextra -fPIC -g3 -I$(GSL_PATH)/include
LDFLAGS = -lm -lgsl -lgslcblas -ldl \
	-L$(GSL_PATH)/lib -L$(GSL_PATH)/lib64 \
	-Wl,--rpath=${GSL_PATH}/lib \
	-Wl,--rpath=.

all: build

build: client server test

format:
	clang-format --style=file -i src/*.[ch] test/*.[ch]

client: xrandom_onlyMoves.so xrandom_MovesAndWalls.so strategy1_2.so strategy1_3.so #MinMax.so

graph.o: src/graph.c src/graph.h
	$(CC) -c -o $@ $< $(CFLAGS)

move.o: src/move.c src/move.h
	$(CC) -c -o $@ $< $(CFLAGS)

common.o: src/common.c src/common.h
	$(CC) -c -o $@ $< $(CFLAGS)

xrandom_onlyMoves.so: src/randomPlayerWithoutWalls.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

xrandom_MovesAndWalls.so: src/randomPlayerWithWalls.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

strategy1.so: src/strategy1.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

strategy1_2.so: src/strategy1_2.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

strategy1_3.so: src/strategy1_3.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

# MinMax.so: src/minmaxPlayer.c src/player.h common.o graph.o
# 	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

MinMax_test: test/MinMax_test.c src/minmaxPlayer.c common.o graph.o
	$(CC) -o $@ $^ $(CFLAGS) $(LDFLAGS) -Isrc

strategy2.so: src/strategy2.c src/player.h common.o graph.o
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS) -Wl,-Bsymbolic

server: src/server.c move.o client graph.o common.o
	$(CC) -o server src/server.c move.o common.o graph.o $(CFLAGS) $(LDFLAGS)

alltests: test/test_simple.c src/graph.h src/graph.c common.o
	$(CC) -o $@ src/graph.c common.o test/test_simple.c $(CFLAGS) -fprofile-arcs -ftest-coverage $(LDFLAGS)

tad_tests : test/test_TAD_state.c src/state.c src/state.h graph.o common.o
	$(CC) -o $@ src/state.c common.o graph.o test/test_TAD_state.c $(CFLAGS) -fprofile-arcs -ftest-coverage $(LDFLAGS) -Isrc

test: alltests tad_tests

install: server client alltests
	cp server alltests *.so install/

dot: test
	if [ ! -f *.dot ]; then \
		./alltests; \
	fi
	for file in *.dot; do \
		dot -Tpdf $$file -o $${file%.dot}.pdf; \
	done

clean:
	@rm -vf *~ src/*~ alltests MinMax_test tad_tests test/*~ *.o *.so server *.gcno *.gcda *.gcov *.pdf *.dot

.PHONY: client install test clean format
