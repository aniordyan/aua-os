#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdlib.h>

long long balance = 0;

int N = 4;
int M = 1000;

pthread_mutex_t mutex;
pthread_spinlock_t spinlock;

bool is_mutex = false;
bool is_short = false;

void* deposit(void* arg) {
    for (int i = 0; i < M; i++) {
        int err;

        if (is_mutex) {
            err = pthread_mutex_lock(&mutex);
        } else {
            err = pthread_spin_lock(&spinlock);
        }

        if (err != 0) {
            fprintf(stderr, "Error acquiring lock: %s\n", strerror(err));
            exit(1);
        }

        balance++;

        if (!is_short) {
            if (usleep(100) == -1) {
                perror("Error in usleep");
                exit(1);
            }
        }

        if (is_mutex) {
            err = pthread_mutex_unlock(&mutex);
        } else {
            err = pthread_spin_unlock(&spinlock);
        }

        if (err != 0) {
            fprintf(stderr, "Error releasing lock: %s\n", strerror(err));
            exit(1);
        }
    }

    return NULL;
}

void* withdraw(void* arg) {
    for (int i = 0; i < M; i++) {
        int err;

        if (is_mutex) {
            err = pthread_mutex_lock(&mutex);
        } else {
            err = pthread_spin_lock(&spinlock);
        }

        if (err != 0) {
            fprintf(stderr, "Error acquiring lock: %s\n", strerror(err));
            exit(1);
        }

        balance--;

        if (!is_short) {
            if (usleep(100) == -1) {
                perror("Error in usleep");
                exit(1);
            }
        }

        if (is_mutex) {
            err = pthread_mutex_unlock(&mutex);
        } else {
            err = pthread_spin_unlock(&spinlock);
        }

        if (err != 0) {
            fprintf(stderr, "Error releasing lock: %s\n", strerror(err));
            exit(1);
        }
    }

    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Specify mutex/spin and short/long\n");
        return 1;
    }

    char* mode = argv[1];
    char* duration = argv[2];

    if ((strcmp(mode, "mutex") != 0 && strcmp(mode, "spin") != 0) ||
        (strcmp(duration, "short") != 0 && strcmp(duration, "long") != 0)) {
        fprintf(stderr, "Invalid mode and/or duration\n");
        return 1;
    }

    is_mutex = (strcmp(mode, "mutex") == 0);
    is_short = (strcmp(duration, "short") == 0);

    int err;

    if (is_mutex) {
        err = pthread_mutex_init(&mutex, NULL);

        if (err != 0) {
            fprintf(stderr, "Error initializing mutex: %s\n", strerror(err));
            return 1;
        }
    } else {
        err = pthread_spin_init(&spinlock, PTHREAD_PROCESS_PRIVATE);

        if (err != 0) {
            fprintf(stderr, "Error initializing spinlock: %s\n", strerror(err));
            return 1;
        }
    }

    pthread_t threads[N];

    int created = 0;
    int status = 0;

    for (int i = 0; i < N; i++) {
        if (i < N / 2) {
            err = pthread_create(&threads[i], NULL, deposit, NULL);
        } else {
            err = pthread_create(&threads[i], NULL, withdraw, NULL);
        }

        if (err != 0) {
            fprintf(stderr, "Error creating thread %d: %s\n",
                    i + 1, strerror(err));
            status = 1;
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++) {
        err = pthread_join(threads[i], NULL);

        if (err != 0) {
            fprintf(stderr, "Error joining thread %d: %s\n",
                    i + 1, strerror(err));
            return 1;
        }
    }

    if (status == 0) {
        printf("Expected balance: 0\n");
        printf("Final balance: %lld\n", balance);
    }

    if (is_mutex) {
        err = pthread_mutex_destroy(&mutex);

        if (err != 0) {
            fprintf(stderr, "Error destroying mutex: %s\n", strerror(err));
            status = 1;
        }
    } else {
        err = pthread_spin_destroy(&spinlock);

        if (err != 0) {
            fprintf(stderr, "Error destroying spinlock: %s\n", strerror(err));
            status = 1;
        }
    }

    return status;
}
