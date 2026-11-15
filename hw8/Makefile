CC = gcc
CFLAGS = -Wall -Wpedantic -O0 -pthread

PROGS = bin_fork_join bin_rendezvous bin_barrier bin_reader_writer \
        bin_reader_writer_nostarve bin_mutex_nostarve

.PHONY: all clean

all: $(PROGS)

bin_fork_join: fork-join.c common_threads.h
	$(CC) $(CFLAGS) -o $@ fork-join.c

bin_rendezvous: rendezvous.c common_threads.h
	$(CC) $(CFLAGS) -o $@ rendezvous.c

bin_barrier: barrier.c common_threads.h
	$(CC) $(CFLAGS) -o $@ barrier.c

bin_reader_writer: reader-writer.c common_threads.h
	$(CC) $(CFLAGS) -o $@ reader-writer.c

bin_reader_writer_nostarve: reader-writer-nostarve.c common_threads.h
	$(CC) $(CFLAGS) -o $@ reader-writer-nostarve.c

bin_mutex_nostarve: mutex-nostarve.c common_threads.h
	$(CC) $(CFLAGS) -o $@ mutex-nostarve.c

clean:
	rm -f $(PROGS)
