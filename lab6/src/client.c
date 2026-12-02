#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

struct Server {
  char ip[255];
  int port;
};

// Структура для передачи данных в поток
struct ClientTask {
  struct Server server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
};

// Функция безопасного умножения по модулю (из серверного шаблона)
uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod) {
  uint64_t result = 0;
  a = a % mod;
  while (b > 0) {
    if (b % 2 == 1)
      result = (result + a) % mod;
    a = (a * 2) % mod;
    b /= 2;
  }
  return result % mod;
}

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) {
    fprintf(stderr, "Out of uint64_t range: %s\n", str);
    return false;
  }
  if (errno != 0)
    return false;
  *val = i;
  return true;
}

// Поток, который общается с одним конкретным сервером
void *ClientThread(void *arg) {
  struct ClientTask *task = (struct ClientTask *)arg;

  struct hostent *hostname = gethostbyname(task->server.ip);
  if (hostname == NULL) {
    fprintf(stderr, "gethostbyname failed with %s\n", task->server.ip);
    return NULL;
  }

  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons(task->server.port);
  server.sin_addr.s_addr = *((unsigned long *)hostname->h_addr);

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) return NULL;

  if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
    fprintf(stderr, "Connection failed to %s:%d\n", task->server.ip, task->server.port);
    close(sck);
    return NULL;
  }

  // Формируем задачу
  char task_data[sizeof(uint64_t) * 3];
  memcpy(task_data, &task->begin, sizeof(uint64_t));
  memcpy(task_data + sizeof(uint64_t), &task->end, sizeof(uint64_t));
  memcpy(task_data + 2 * sizeof(uint64_t), &task->mod, sizeof(uint64_t));

  if (send(sck, task_data, sizeof(task_data), 0) < 0) {
    close(sck);
    return NULL;
  }

  // Получаем ответ
  char response[sizeof(uint64_t)];
  if (recv(sck, response, sizeof(response), 0) < 0) {
    close(sck);
    return NULL;
  }

  memcpy(&task->result, response, sizeof(uint64_t));
  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  char servers_file[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1) break;

    switch (c) {
    case 0:
      if (option_index == 0) ConvertStringToUI64(optarg, &k);
      else if (option_index == 1) ConvertStringToUI64(optarg, &mod);
      else if (option_index == 2) strncpy(servers_file, optarg, sizeof(servers_file) - 1);
      break;
    case '?':
      printf("Arguments error\n");
      break;
    }
  }

  if (k == 0 || mod == 0 || !strlen(servers_file)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n", argv[0]);
    return 1;
  }

  // 1. Читаем сервера из файла
  FILE *f = fopen(servers_file, "r");
  if (!f) { perror("fopen"); return 1; }

  struct Server servers[64];
  int servers_num = 0;
  char line[256];

  while (fgets(line, sizeof(line), f) && servers_num < 64) {
    line[strcspn(line, "\r\n")] = 0; // Убираем \n
    char *colon = strchr(line, ':');
    if (colon) {
      *colon = '\0';
      strcpy(servers[servers_num].ip, line);
      servers[servers_num].port = atoi(colon + 1);
      servers_num++;
    }
  }
  fclose(f);

  if (servers_num == 0) {
    fprintf(stderr, "No valid servers found in %s\n", servers_file);
    return 1;
  }

  // 2. Разбиваем k на куски для каждого сервера
  uint64_t chunk_size = k / servers_num;
  uint64_t remainder = k % servers_num;
  uint64_t current_begin = 1;

  pthread_t threads[servers_num];
  struct ClientTask tasks[servers_num];

  for (int i = 0; i < servers_num; i++) {
    tasks[i].server = servers[i];
    tasks[i].mod = mod;
    tasks[i].begin = current_begin;
    
    uint64_t current_chunk = chunk_size + (i < remainder ? 1 : 0);
    tasks[i].end = current_begin + current_chunk - 1;
    if (current_chunk == 0) tasks[i].end = tasks[i].begin - 1;

    current_begin = tasks[i].end + 1;

    // Запускаем поток для каждого сервера (ПАРАЛЛЕЛЬНО)
    pthread_create(&threads[i], NULL, ClientThread, (void *)&tasks[i]);
  }

  // 3. Ждем ответы от всех серверов
  uint64_t final_result = 1;
  for (int i = 0; i < servers_num; i++) {
    pthread_join(threads[i], NULL);
    final_result = MultModulo(final_result, tasks[i].result, mod);
  }

  // 4. Выводим итог
  printf("answer: %llu\n", final_result);
  return 0;
}