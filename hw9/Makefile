CC = gcc
CFLAGS = -Wall -Wpedantic -O0

PROGS = bin_mystat bin_myls bin_mytail bin_myfind

.PHONY: all clean

all: $(PROGS)

bin_mystat: mystat.c common.h
	$(CC) $(CFLAGS) -o $@ mystat.c

bin_myls: myls.c common.h
	$(CC) $(CFLAGS) -o $@ myls.c

bin_mytail: mytail.c common.h
	$(CC) $(CFLAGS) -o $@ mytail.c

bin_myfind: myfind.c common.h
	$(CC) $(CFLAGS) -o $@ myfind.c

clean:
	rm -f $(PROGS)
