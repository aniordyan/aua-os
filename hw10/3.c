#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 8

#define P 2
#define C 2
#define K 10

int buffer[BUFFER_SIZE];
int in_pos = 0;
int out_pos = 0;

sem_t empty_slots;
sem_t full_slots;
pthread_mutex_t buffer_mutex;

void* producer(void* arg) {
    int id = *(int*)arg;

    for (int i = 0; i < K; i++) {

        if (sem_wait(&empty_slots) == -1) {
            perror("Error waiting on empty_slots");
            exit(1);
        }

        int err = pthread_mutex_lock(&buffer_mutex);

        if (err != 0) {
            fprintf(stderr, "Error locking mutex: %s\n", strerror(err));
            exit(1);
        }

        buffer[in_pos] = i;

        printf("Producer %d produced: %d at position %d\n", id, i, in_pos);

        in_pos = (in_pos + 1) % BUFFER_SIZE;

        err = pthread_mutex_unlock(&buffer_mutex);

        if (err != 0) {
            fprintf(stderr, "Error unlocking mutex: %s\n", strerror(err));
            exit(1);
        }

        if (sem_post(&full_slots) == -1) {
            perror("Error posting full_slots");
            exit(1);
        }
    }

    return NULL;
}

void* consumer(void* arg) {
    int id = *(int*)arg;

    for (int i = 0; i < P * K / C; i++) {

        if (sem_wait(&full_slots) == -1) {
            perror("Error waiting on full_slots");
            exit(1);
        }

        int err = pthread_mutex_lock(&buffer_mutex);

        if (err != 0) {
            fprintf(stderr, "Error locking mutex: %s\n", strerror(err));
            exit(1);
        }

        int item = buffer[out_pos];

        printf("Consumer %d consumed: %d from position %d\n", id, item, out_pos);

        out_pos = (out_pos + 1) % BUFFER_SIZE;

        err = pthread_mutex_unlock(&buffer_mutex);

        if (err != 0) {
            fprintf(stderr, "Error unlocking mutex: %s\n", strerror(err));
            exit(1);
        }

        if (sem_post(&empty_slots) == -1) {
            perror("Error posting empty_slots");
            exit(1);
        }
    }

    return NULL;
}

int main() {
    if (sem_init(&empty_slots, 0, BUFFER_SIZE) == -1) {
        perror("Error initializing empty_slots");
        return 1;
    }

    if (sem_init(&full_slots, 0, 0) == -1) {
        perror("Error initializing full_slots");

        if (sem_destroy(&empty_slots) == -1) {
            perror("Error destroying empty_slots");
        }

        return 1;
    }

    int err = pthread_mutex_init(&buffer_mutex, NULL);

    if (err != 0) {
        fprintf(stderr, "Error initializing mutex: %s\n", strerror(err));

        if (sem_destroy(&empty_slots) == -1) {
            perror("Error destroying empty_slots");
        }

        if (sem_destroy(&full_slots) == -1) {
            perror("Error destroying full_slots");
        }

        return 1;
    }

    pthread_t producers[P];
    pthread_t consumers[C];

    int producer_ids[P];
    int consumer_ids[C];

    for (int i = 0; i < P; i++) {
        producer_ids[i] = i + 1;

        err = pthread_create(&producers[i], NULL, producer, &producer_ids[i]);

        if (err != 0) {
            fprintf(stderr, "Error creating producer thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    for (int i = 0; i < C; i++) {
        consumer_ids[i] = i + 1;

        err = pthread_create(&consumers[i], NULL, consumer, &consumer_ids[i]);

        if (err != 0) {
            fprintf(stderr, "Error creating consumer thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    for (int i = 0; i < P; i++) {
        err = pthread_join(producers[i], NULL);

        if (err != 0) {
            fprintf(stderr, "Error joining producer thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    for (int i = 0; i < C; i++) {
        err = pthread_join(consumers[i], NULL);

        if (err != 0) {
            fprintf(stderr, "Error joining consumer thread %d: %s\n", i + 1, strerror(err));
            return 1;
        }
    }

    if (sem_destroy(&empty_slots) == -1) {
        perror("Error destroying empty_slots");
        exit(1);
    }

    if (sem_destroy(&full_slots) == -1) {
        perror("Error destroying full_slots");
        exit(1);
    }

    err = pthread_mutex_destroy(&buffer_mutex);

    if (err != 0) {
        fprintf(stderr, "Error destroying mutex: %s\n", strerror(err));
        exit(1);
    }

    return 0;
}
