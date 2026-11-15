#include "common_threads.h"

typedef struct {
    int m_room1;
    int m_room2;
    Semaphore m_mutex;
    Semaphore m_t1;
    Semaphore m_t2;
} NsMutex;

void ns_mutex_init(NsMutex *m) {
    m->m_room1 = 0;
    m->m_room2 = 0;
    Sem_init(&m->m_mutex, 1);
    Sem_init(&m->m_t1, 1);
    Sem_init(&m->m_t2, 0);
}

void ns_mutex_acquire(NsMutex *m) {
    Sem_wait(&m->m_mutex);
    m->m_room1++;
    Sem_post(&m->m_mutex);

    Sem_wait(&m->m_t1);
    m->m_room2++;
    Sem_wait(&m->m_mutex);
    m->m_room1--;
    if (m->m_room1 == 0) {
        Sem_post(&m->m_mutex);
        Sem_post(&m->m_t2);
    } else {
        Sem_post(&m->m_mutex);
        Sem_post(&m->m_t1);
    }

    Sem_wait(&m->m_t2);
    m->m_room2--;
}

void ns_mutex_release(NsMutex *m) {
    if (m->m_room2 == 0) {
        Sem_post(&m->m_t1);
    } else {
        Sem_post(&m->m_t2);
    }
}

static int num_threads = 0;
static int loops       = 0
static int counter     = 0;
static int in_cs       = 0;
NsMutex m;

void* worker(void* arg) {
    ThreadInfo *t = (ThreadInfo *)arg;
    t->m_maxWaitUs = 0;
    for (int i = 0; i < loops; i++) {
        long asked = current_time_us();
        ns_mutex_acquire(&m);
        long waited = current_time_us() - asked;
        if (waited > t->m_maxWaitUs) t->m_maxWaitUs = waited;

        CHECK(++in_cs == 1);
        counter++;
        in_cs--;

        ns_mutex_release(&m);
    }
    return NULL;
}

int main(int argc, char** argv) {
    if (argc != 1 && argc != 3) {
        fprintf(stderr, "usage: %s [num_threads loops]\n", argv[0]);
        exit(1);
    }

    num_threads = 8;
    loops       = 100000;
    if (argc == 3)
    {
        num_threads = atoi(argv[1]);
        loops       = atoi(argv[2]);

    }
    CHECK(num_threads > 0 && loops >= 0);

    pthread_t p[num_threads];
    ThreadInfo t[num_threads];

    printf("parent: begin (%d threads x %d loops)\n", num_threads, loops);
    ns_mutex_init(&m);

    for (int i = 0; i < num_threads; i++) {
        t[i].m_id = i;
        Pthread_create(&p[i], NULL, worker, &t[i]);
    }
    for (int i = 0; i < num_threads; i++) {
        Pthread_join(p[i], NULL);
    }

    for (int i = 0; i < num_threads; i++) {
        printf("thread %d: longest wait for the mutex %ld us\n",
               t[i].m_id, t[i].m_maxWaitUs);
    }
    printf("counter = %d (expected %d)\n", counter, num_threads * loops);
    printf("parent: end\n");
    return counter == num_threads * loops ? 0 : 1;
}
