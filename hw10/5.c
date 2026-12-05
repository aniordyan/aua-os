#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define K 3
#define N 10

sem_t printers;
pthread_mutex_t counter;

int active_jobs = 0;
int max_active_jobs = 0;

void* print_job(void* arg) {
    int id = *(int*)arg;

    printf("Thread %d is waiting for a printer\n", id);

    if (sem_wait(&printers) == -1) {
        perror("Error waiting for printer");
        exit(1);
    }

    int err = pthread_mutex_lock(&counter);

    if (err != 0) {
        fprintf(stderr, "Error locking mutex: %s\n", strerror(err));
        exit(1);
    }

    active_jobs++;

    if (active_jobs > max_active_jobs) {
        max_active_jobs = active_jobs;
    }

    printf("Thread %d is printing. Active jobs: %d\n",
           id, active_jobs);

    err = pthread_mutex_unlock(&counter);

    if (err != 0) {
        fprintf(stderr, "Error unlocking mutex: %s\n", strerror(err));
        exit(1);
    }

    if (usleep(1000000) == -1) {
        perror("Error simulating printing");
        exit(1);
    }

    err = pthread_mutex_lock(&counter);

    if (err != 0) {
        fprintf(stderr, "Error locking mutex: %s\n", strerror(err));
        exit(1);
    }

    active_jobs--;

    printf("Thread %d finished printing. Active jobs: %d\n",
           id, active_jobs);

    err = pthread_mutex_unlock(&counter);

    if (err != 0) {
        fprintf(stderr, "Error unlocking mutex: %s\n", strerror(err));
        exit(1);
    }

    if (sem_post(&printers) == -1) {
        perror("Error releasing printer");
        exit(1);
    }

    return NULL;
}

int main() {
    pthread_t threads[N];
    int thread_ids[N];

    if (sem_init(&printers, 0, K) == -1) {
        perror("Error initializing printers semaphore");
        return 1;
    }

    int err = pthread_mutex_init(&counter, NULL);

    if (err != 0) {
        fprintf(stderr, "Error initializing mutex: %s\n", strerror(err));

        if (sem_destroy(&printers) == -1) {
            perror("Error destroying printers semaphore");
        }

        return 1;
    }

    for (int i = 0; i < N; i++) {
        thread_ids[i] = i + 1;

        err = pthread_create(&threads[i], NULL, print_job, &thread_ids[i]);

        if (err != 0) {
            fprintf(stderr, "Error creating thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    for (int i = 0; i < N; i++) {
        err = pthread_join(threads[i], NULL);

        if (err != 0) {
            fprintf(stderr, "Error joining thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    printf("\nTotal printers: %d\n", K);
    printf("Total print jobs: %d\n", N);
    printf("Final active jobs: %d\n", active_jobs);
    printf("Maximum simultaneous print jobs: %d\n", max_active_jobs);


    if (max_active_jobs <= K) {
        printf("Printer limit was never exceeded.\n");
    } else {
        fprintf(stderr, "Printer limit was exceeded!\n");
        return 1;
    }

    if (sem_destroy(&printers) == -1) {
        perror("Error destroying printers semaphore");
        exit(1);
    }

    err = pthread_mutex_destroy(&counter);

    if (err != 0) {
        fprintf(stderr, "Error destroying mutex: %s\n", strerror(err));
        exit(1);
    }

    return 0;
}
