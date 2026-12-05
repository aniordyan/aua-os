#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <string.h>

#define N 10

sem_t semA;
sem_t semB;
sem_t semC;

void* thread_A(void* arg) {
    for (int i = 0; i < N; i++) {

        if (sem_wait(&semA) == -1) {
            perror("Error waiting on semA");
            exit(1);
        }

        printf("A %d\n", i);

        if (sem_post(&semB) == -1) {
            perror("Error posting semB");
            exit(1);
        }
    }

    return NULL;
}

void* thread_B(void* arg) {
    for (int i = 0; i < N; i++) {

        if (sem_wait(&semB) == -1) {
            perror("Error waiting on semB");
            exit(1);
        }

        printf("B %d\n", i);

        if (sem_post(&semC) == -1) {
            perror("Error posting semC");
            exit(1);
        }
    }

    return NULL;
}

void* thread_C(void* arg) {
    for (int i = 0; i < N; i++) {

        if (sem_wait(&semC) == -1) {
            perror("Error waiting on semC");
            exit(1);
        }

        printf("C %d\n", i);

        if (sem_post(&semA) == -1) {
            perror("Error posting semA");
            exit(1);
        }
    }

    return NULL;
}

int main() {
    pthread_t A, B, C;

    if (sem_init(&semA, 0, 1) == -1) {
        perror("Error initializing semA");
        return 1;
    }

    if (sem_init(&semB, 0, 0) == -1) {
        perror("Error initializing semB");

        if (sem_destroy(&semA) == -1) {
            perror("Error destroying semA");
        }

        return 1;
    }

    if (sem_init(&semC, 0, 0) == -1) {
        perror("Error initializing semC");

        if (sem_destroy(&semA) == -1) {
            perror("Error destroying semA");
        }

        if (sem_destroy(&semB) == -1) {
            perror("Error destroying semB");
        }

        return 1;
    }

    int err = pthread_create(&A, NULL, thread_A, NULL);

    if (err != 0) {
        fprintf(stderr, "Error creating thread A: %s\n", strerror(err));
        return 1;
    }

    err = pthread_create(&B, NULL, thread_B, NULL);

    if (err != 0) {
        fprintf(stderr, "Error creating thread B: %s\n", strerror(err));
        return 1;
    }

    err = pthread_create(&C, NULL, thread_C, NULL);

    if (err != 0) {
        fprintf(stderr, "Error creating thread C: %s\n", strerror(err));
        return 1;
    }

    err = pthread_join(A, NULL);

    if (err != 0) {
        fprintf(stderr, "Error joining thread A: %s\n", strerror(err));
        return 1;
    }

    err = pthread_join(B, NULL);

    if (err != 0) {
        fprintf(stderr, "Error joining thread B: %s\n", strerror(err));
        return 1;
    }

    err = pthread_join(C, NULL);

    if (err != 0) {
        fprintf(stderr, "Error joining thread C: %s\n", strerror(err));
        return 1;
    }

    if (sem_destroy(&semA) == -1) {
        perror("Error destroying semA");
        exit(1);
    }

    if (sem_destroy(&semB) == -1) {
        perror("Error destroying semB");
        exit(1);

    }

    if (sem_destroy(&semC) == -1) {
        perror("Error destroying semC");
        exit(1);

    }

    return 0;
}
