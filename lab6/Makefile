CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread

all: client server

client: src/client.c
	$(CC) $(CFLAGS) -o client src/client.c

server: src/server.c
	$(CC) $(CFLAGS) -o server src/server.c

clean:
	rm -f client server