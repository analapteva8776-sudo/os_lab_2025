#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>   // Для kill, signal, SIGALRM
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <getopt.h>

#include "find_min_max.h"
#include "utils.h"

// Глобальные переменные для обработчика сигнала
volatile sig_atomic_t is_timeout = 0;
pid_t *child_pids = NULL;
int total_children = 0;

// Обработчик сигнала SIGALRM
void alarm_handler(int sig) {
    is_timeout = 1;
    // Убиваем всех известных детей
    for (int i = 0; i < total_children; i++) {
        if (child_pids[i] > 0) {
            kill(child_pids[i], SIGKILL);
        }
    }
}

int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  int timeout = 0; // Таймаут по умолчанию 0 (не задан)
  bool with_files = false;

  while (true) {
    int current_optind = optind ? optind : 1;

    static struct option options[] = {
        {"seed", required_argument, 0, 0},
        {"array_size", required_argument, 0, 0},
        {"pnum", required_argument, 0, 0},
        {"by_files", no_argument, 0, 'f'},
        {"timeout", required_argument, 0, 't'}, // Добавили опцию
        {0, 0, 0, 0}
    };

    int option_index = 0;
    // Обратите внимание на строку "ft:" — f без аргумента, t: с аргументом
    int c = getopt_long(argc, argv, "ft:", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0:
            seed = atoi(optarg);
            if (seed <= 0) { printf("seed is a positive number\n"); return 1; }
            break;
          case 1:
            array_size = atoi(optarg);
            if (array_size <= 0) { printf("array_size is a positive number\n"); return 1; }
            break;
          case 2:
            pnum = atoi(optarg);
            if (pnum <= 0) { printf("pnum is a positive number\n"); return 1; }
            break;
          case 3:
            with_files = true;
            break;
        }
        break;
      case 'f':
        with_files = true;
        break;
      case 't':
        timeout = atoi(optarg);
        if (timeout < 0) { printf("timeout must be non-negative\n"); return 1; }
        break;
      case '?':
        break;

      default:
        printf("getopt returned character code 0%o?\n", c);
    }
  }

  if (optind < argc) {
    printf("Has at least one no option argument\n");
    return 1;
  }

  if (seed == -1 || array_size == -1 || pnum == -1) {
    printf("Usage: %s --seed \"num\" --array_size \"num\" --pnum \"num\" [--timeout \"num\"] [--by_files]\n", argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);
  int active_child_processes = 0;

  // Выделяем память под хранение PID-ов детей
  child_pids = malloc(sizeof(pid_t) * pnum);
  total_children = pnum;

  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  int pipes[pnum][2];
  char filenames[pnum][20];

  for (int i = 0; i < pnum; i++) {
    if (with_files) {
        sprintf(filenames[i], "temp_file_%d.txt", i);
    } else {
        if (pipe(pipes[i]) == -1) { perror("pipe failed"); return 1; }
    }

    pid_t child_pid = fork();
    if (child_pid >= 0) {
      active_child_processes += 1;
      if (child_pid == 0) {
        // child process
        unsigned int begin = i * (array_size / pnum);
        unsigned int end = (i + 1) * (array_size / pnum);
        if (i == pnum - 1) end = array_size;

        struct MinMax min_max = GetMinMax(array, begin, end);

        if (with_files) {
          FILE *f = fopen(filenames[i], "w");
          if (f == NULL) { perror("fopen failed"); return 1; }
          fprintf(f, "%d %d", min_max.min, min_max.max);
          fclose(f);
        } else {
          close(pipes[i][0]);
          write(pipes[i][1], &min_max, sizeof(struct MinMax));
          close(pipes[i][1]);
        }
        return 0;
      } else {
          // Родитель записывает PID ребенка
          child_pids[i] = child_pid;
      }
    } else {
      printf("Fork failed!\n");
      return 1;
    }
  }

  // --- БЛОК ОЖИДАНИЯ С ТАЙМАУТОМ ---
  if (timeout > 0) {
      // Ставим обработчик на SIGALRM
      signal(SIGALRM, alarm_handler);
      // Запускаем таймер
      alarm(timeout);
  }

  while (active_child_processes > 0) {
      int status;
      // WNOHANG — неблокирующий wait. Возвращает 0, если дети ещё работают
      pid_t pid = waitpid(-1, &status, WNOHANG);
      
      if (pid > 0) {
          // Один ребенок завершился
          active_child_processes -= 1;
      } else if (pid == 0) {
          // Дети еще работают. Если сработал таймаут — выходим из цикла
          if (is_timeout) {
              printf("\n[TIMEOUT] Timeout reached! Killing processes...\n");
              // Обработчик уже послал SIGKILL. Ждем, пока они умрут.
              break; 
          }
          // Небольшая пауза, чтобы не грузить процессор на 100%
          usleep(10000); // 10 мс
      } else {
          // Ошибка или все дети уже завершились
          break;
      }
  }

  // Если вышли по таймауту, дочищаем оставшихся зомби
  if (is_timeout) {
      while (waitpid(-1, NULL, 0) > 0); 
  }

  // Отменяем будильник, если успели
  alarm(0);

  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;

  // Собираем результаты (как и раньше)
  for (int i = 0; i < pnum; i++) {
    int min = INT_MAX;
    int max = INT_MIN;

    if (with_files) {
      FILE *f = fopen(filenames[i], "r");
      if (f == NULL) continue; // Если файл не создался (процесс убит)
      if (fscanf(f, "%d %d", &min, &max) != 2) {
          fclose(f); remove(filenames[i]); continue;
      }
      fclose(f);
      remove(filenames[i]);
    } else {
      struct MinMax temp_min_max;
      close(pipes[i][1]);
      // Если процесс убит, read вернет 0 (EOF) или -1
      if (read(pipes[i][0], &temp_min_max, sizeof(struct MinMax)) == sizeof(struct MinMax)) {
          min = temp_min_max.min;
          max = temp_min_max.max;
      }
      close(pipes[i][0]);
    }

    if (min != INT_MAX && min < min_max.min) min_max.min = min;
    if (max != INT_MIN && max > min_max.max) min_max.max = max;
  }

  struct timeval finish_time;
  gettimeofday(&finish_time, NULL);

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);
  free(child_pids);

  if (is_timeout && min_max.min == INT_MAX) {
      printf("Min: N/A\nMax: N/A (Processes were killed)\n");
  } else {
      printf("Min: %d\n", min_max.min);
      printf("Max: %d\n", min_max.max);
  }
  printf("Elapsed time: %fms\n", elapsed_time);
  fflush(NULL);
  return 0;
}