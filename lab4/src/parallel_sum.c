#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>
#include <sys/time.h>

#include "sum_lib.h"
#include "utils.h" // Из лабы 3 (для GenerateArray)

// Функция для потока
void *ThreadSum(void *args) {
  struct SumArgs *sum_args = (struct SumArgs *)args;
  // Возвращаем результат как указатель (трюк с size_t)
  return (void *)(size_t)Sum(sum_args);
}

int main(int argc, char **argv) {
  uint32_t threads_num = 0;
  uint32_t array_size = 0;
  uint32_t seed = 0;

  // Разбор аргументов командной строки
  while (1) {
    static struct option options[] = {
        {"threads_num", required_argument, 0, 0},
        {"seed", required_argument, 0, 0},
        {"array_size", required_argument, 0, 0},
        {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0: threads_num = atoi(optarg); break;
          case 1: seed = atoi(optarg); break;
          case 2: array_size = atoi(optarg); break;
        }
        break;
      default:
        printf("Usage: %s --threads_num \"num\" --seed \"num\" --array_size \"num\"\n", argv[0]);
        return 1;
    }
  }

  if (threads_num == 0 || array_size == 0) {
      printf("Usage: %s --threads_num \"num\" --seed \"num\" --array_size \"num\"\n", argv[0]);
      return 1;
  }

  // Генерация массива (вне замера времени)
  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);

  // Подготовка структур для потоков
  pthread_t threads[threads_num];
  struct SumArgs args[threads_num];

  // Распределение работы
  for (uint32_t i = 0; i < threads_num; i++) {
    args[i].array = array;
    args[i].begin = i * (array_size / threads_num);
    args[i].end = (i + 1) * (array_size / threads_num);
    if (i == threads_num - 1) {
      args[i].end = array_size; // Последний поток забирает остаток
    }
  }

  // --- НАЧАЛО ЗАМЕРА ВРЕМЕНИ ---
  struct timeval start_time, finish_time;
  gettimeofday(&start_time, NULL);

  // Создание потоков
  for (uint32_t i = 0; i < threads_num; i++) {
    if (pthread_create(&threads[i], NULL, ThreadSum, (void *)&args[i])) {
      printf("Error: pthread_create failed!\n");
      return 1;
    }
  }

  // Ожидание завершения потоков и сбор результатов
  int total_sum = 0;
  for (uint32_t i = 0; i < threads_num; i++) {
    int sum = 0;
    pthread_join(threads[i], (void **)&sum);
    total_sum += sum;
  }

  // --- КОНЕЦ ЗАМЕРА ВРЕМЕНИ ---
  gettimeofday(&finish_time, NULL);

  // Подсчет времени в миллисекундах
  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);
  
  printf("Total: %d\n", total_sum);
  printf("Elapsed time: %fms\n", elapsed_time);
  
  return 0;
}