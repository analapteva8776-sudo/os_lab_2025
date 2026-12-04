#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct sockaddr SADDR;

int main(int argc, char *argv[]) {
  if (argc != 4) {
    printf("Usage: %s <ip> <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  const char *ip = argv[1];
  int port = atoi(argv[2]);
  int bufsize = atoi(argv[3]);
  char *buf = malloc(bufsize);

  int fd;
  int nread;
  struct sockaddr_in servaddr;
  const size_t SIZE = sizeof(struct sockaddr_in);

  if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket creating");
    exit(1);
  }

  memset(&servaddr, 0, SIZE);
  servaddr.sin_family = AF_INET;

  if (inet_pton(AF_INET, ip, &servaddr.sin_addr) <= 0) {
    perror("bad address");
    exit(1);
  }

  servaddr.sin_port = htons(port);

  if (connect(fd, (SADDR *)&servaddr, SIZE) < 0) {
    perror("connect");
    exit(1);
  }

  write(1, "Input message to send\n", 22);
  while ((nread = read(0, buf, bufsize)) > 0) {
    if (write(fd, buf, nread) < 0) {
      perror("write");
      exit(1);
    }
  }

  close(fd);
  free(buf);
  exit(0);
}