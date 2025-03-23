CC?=gcc
GSL_PATH ?= /lib/x86_64-linux-gnu
CFLAGS = -std=c99 -Wall -Wextra -fPIC -g3 -I$(GSL_PATH)/include
LDFLAGS = -lm -lgsl -lgslcblas -ldl \
	-L$(GSL_PATH)/lib -L$(GSL_PATH)/lib64 \
	-Wl,--rpath=${GSL_PATH}/lib

all: build

build: client server

client: client1.so client2.so

client1.so: src/player1.c src/player.h
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS)

client2.so: src/player2.c src/player.h
	$(CC) -shared -o $@ $^ $(CFLAGS) $(LDFLAGS)

server: src/server.c src/graph.c
	$(CC) -o graph.o -c src/graph.c $(CFLAGS)
	$(CC) -o server src/server.c graph.o $(CFLAGS) $(LDFLAGS) -L. -Wl,--rpath=. ./client1.so ./client2.so

alltests:

test: alltests

install: server client
	cp server client1.so client2.so install/

clean:
	@rm -vf *~ src/*~ test/*~ *.o *.so server

.PHONY: client install test clean
