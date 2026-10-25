CC=gcc
CFLAGS=-I. -Wall

all: parallel_min_max process_memory parallel_sum

parallel_min_max: parallel_min_max.c find_min_max.c utils.c
	$(CC) -o parallel_min_max parallel_min_max.c find_min_max.c utils.c $(CFLAGS)

process_memory: process_memory.c
	$(CC) -o process_memory process_memory.c $(CFLAGS)

parallel_sum: parallel_sum.c sum_lib.c utils.c
	$(CC) -o parallel_sum parallel_sum.c sum_lib.c utils.c $(CFLAGS) -pthread

clean:
	rm -f parallel_min_max process_memory parallel_sum

.PHONY: all clean

