CC = gcc
CFLAGS = -Wall -Wpedantic -O0

.PHONY: all clean

all: build

build: main.c
	$(CC) $(CFLAGS) -o bin_locked_dsts main.c dsts.c

clean:
	rm bin*
