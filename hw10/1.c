#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>

long long counter = 0;

int N = 4;
int M = 1000000;

pthread_mutex_t mutex;
pthread_spinlock_t spinlock;

void* thread_function(void* arg) {
    for (int i = 0; i < M; i++) {
        counter++;
    }

    return NULL;
}

void* thread_function_mutex(void* arg) {
    for (int i = 0; i < M; i++) {
        int err = pthread_mutex_lock(&mutex);

        if (err != 0) {
            fprintf(stderr, "Error locking mutex: %s\n", strerror(err));
            exit(1);
        }

        counter++;

        err = pthread_mutex_unlock(&mutex);

        if (err != 0) {
            fprintf(stderr, "Error unlocking mutex: %s\n", strerror(err));
            exit(1);
        }
    }

    return NULL;
}

void* thread_function_spinlock(void* arg) {
    for (int i = 0; i < M; i++) {
        int err = pthread_spin_lock(&spinlock);

        if (err != 0) {
            fprintf(stderr, "Error locking spinlock: %s\n", strerror(err));
            exit(1);
        }

        counter++;

        err = pthread_spin_unlock(&spinlock);

        if (err != 0) {
            fprintf(stderr, "Error unlocking spinlock: %s\n", strerror(err));
            exit(1);
        }
    }

    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Provide mode (A/B/C)\n");
        return 1;
    }

    char mode = argv[1][0];

    if (strlen(argv[1]) != 1 ||
        (mode != 'A' && mode != 'B' && mode != 'C')) {
        fprintf(stderr, "Invalid mode\n");
        return 1;
    }

    pthread_t threads[N];

    int err;

    if (mode == 'B') {
        err = pthread_mutex_init(&mutex, NULL);

        if (err != 0) {
            fprintf(stderr, "Error initializing mutex: %s\n", strerror(err));
            return 1;
        }
    }

    if (mode == 'C') {
        err = pthread_spin_init(&spinlock, PTHREAD_PROCESS_PRIVATE);

        if (err != 0) {
            fprintf(stderr, "Error initializing spinlock: %s\n", strerror(err));
            return 1;
        }
    }

    int created = 0;
    int status = 0;

    for (int i = 0; i < N; i++) {
        if (mode == 'A') {
            err = pthread_create(&threads[i], NULL, thread_function, NULL);
        } else if (mode == 'B') {
            err = pthread_create(&threads[i], NULL, thread_function_mutex, NULL);
        } else {
            err = pthread_create(&threads[i], NULL, thread_function_spinlock, NULL);
        }

        if (err != 0) {
            fprintf(stderr, "Error creating thread %d: %s\n", i + 1, strerror(err));
            status = 1;
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++) {
        err = pthread_join(threads[i], NULL);

        if (err != 0) {
            fprintf(stderr, "Error joining thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    if (status == 0) {
        printf("Expected counter value: %lld\n", (long long)N * M);
        printf("Actual counter value: %lld\n", counter);
    }

    if (mode == 'B') {
        err = pthread_mutex_destroy(&mutex);

        if (err != 0) {
            fprintf(stderr, "Error destroying mutex: %s\n", strerror(err));
            status = 1;
        }
    }

    if (mode == 'C') {
        err = pthread_spin_destroy(&spinlock);

        if (err != 0) {
            fprintf(stderr, "Error destroying spinlock: %s\n", strerror(err));
            status = 1;
        }
    }

    return status;
}
