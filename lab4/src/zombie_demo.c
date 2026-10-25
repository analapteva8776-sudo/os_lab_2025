#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        return 1;
    }

    if (pid == 0) {
        // Дочерний процесс
        printf("Child process (PID: %d) finished execution.\n", getpid());
        exit(0); // Ребенок умирает, но остается зомби для родителя
    } else {
        // Родительский процесс
        printf("Parent process (PID: %d) created child (PID: %d).\n", getpid(), pid);
        printf("Parent is sleeping for 30 seconds. Check 'ps' in another terminal!\n");
        
        // Родитель НЕ вызывает wait(). Он просто спит.
        // Пока он спит, ребенок будет висеть как зомби (Z).
        sleep(30); 
        
        printf("Parent woke up. Now cleaning up zombie with wait().\n");
        wait(NULL); // Вот тут зомби исчезнет
        printf("Zombie cleaned up. Exiting.\n");
    }

    return 0;
}