CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
AR = ar
ARFLAGS = rcs

all: client server

libcommon.a: src/common.o
	$(AR) $(ARFLAGS) $@ $^

src/common.o: src/common.c src/common.h
	$(CC) $(CFLAGS) -c src/common.c -o src/common.o

client: src/client.c libcommon.a
	$(CC) $(CFLAGS) -o client src/client.c -L. -lcommon

server: src/server.c libcommon.a
	$(CC) $(CFLAGS) -o server src/server.c -L. -lcommon

clean:
	rm -f client server src/common.o libcommon.a