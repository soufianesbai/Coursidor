CC?=gcc
GSL_PATH ?= /lib/x86_64-linux-gnu
CFLAGS = -std=c99 -Wall -Wextra -fPIC -g3 -I$(GSL_PATH)/include
LDFLAGS = -lm -lgsl -lgslcblas -ldl \
	-L$(GSL_PATH)/lib -L$(GSL_PATH)/lib64 \
	-Wl,--rpath=${GSL_PATH}/lib

all: build

build: server client

server: src/server.c src/graph.c
	$(CC) -o graph.o -c src/graph.c $(CFLAGS)
	$(CC) -o server src/server.c graph.o $(LDFLAGS) -L. client1 client2

client: client1.so client2.so

client1.so: src/player1.c src/player.h
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS)

client2.so: src/player1.c src/player.h
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS)

alltests:

test: alltests

install: server client test
	cp server client1.so client2.so install/

clean:
	@rm -f *~ src/*~ test/*~

.PHONY: client install test clean
