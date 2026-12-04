CC = gcc
CFLAGS = -Wall -Wextra -O2

all: tcpclient tcpserver udpclient udpserver

tcpclient: src/tcpclient.c
	$(CC) $(CFLAGS) -o tcpclient src/tcpclient.c

tcpserver: src/tcpserver.c
	$(CC) $(CFLAGS) -o tcpserver src/tcpserver.c

udpclient: src/udpclient.c
	$(CC) $(CFLAGS) -o udpclient src/udpclient.c

udpserver: src/udpserver.c
	$(CC) $(CFLAGS) -o udpserver src/udpserver.c

clean:
	rm -f tcpclient tcpserver udpclient udpserver