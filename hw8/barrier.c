#include <unistd.h>
#include "common_threads.h"

typedef struct {
    Semaphore m_mutex;
    Semaphore m_turnstile;
    int m_count;
    int m_numThreads;
} Barrier;

Barrier b;

void barrier_init(Barrier *b, int num_threads) {
    b->m_count = 0;
    b->m_numThreads = num_threads;
    Sem_init(&b->m_mutex, 1);
    Sem_init(&b->m_turnstile, 0);
}

void barrier(Barrier *b) {
    Sem_wait(&b->m_mutex);
    b->m_count++;
    if (b->m_count == b->m_numThreads) {
        Sem_post(&b->m_turnstile);
    }
    Sem_post(&b->m_mutex);

    Sem_wait(&b->m_turnstile);
    Sem_post(&b->m_turnstile);
}

void *child(void *arg) {
    ThreadInfo *t = (ThreadInfo *)arg;
    printf("child %d: before\n", t->m_id);
    usleep((useconds_t)(rand() % 500000));
    barrier(&b);
    printf("child %d: after\n", t->m_id);
    return NULL;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s num_threads\n", argv[0]);
        exit(1);
    }
    int num_threads = atoi(argv[1]);
    CHECK(num_threads > 0);

    pthread_t p[num_threads];
    ThreadInfo t[num_threads];

    printf("parent: begin\n");
    barrier_init(&b, num_threads);

    for (int i = 0; i < num_threads; i++) {
        t[i].m_id = i;
        Pthread_create(&p[i], NULL, child, &t[i]);
    }
    for (int i = 0; i < num_threads; i++) {
        Pthread_join(p[i], NULL);
    }

    printf("parent: end\n");
    return 0;
}
