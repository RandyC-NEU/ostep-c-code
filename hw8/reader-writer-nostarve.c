#include <unistd.h>
#include "common_threads.h"

void rwlock_init(RwLock *rw) {
    rw->m_readers = 0;
    Sem_init(&rw->m_lock, 1);
    Sem_init(&rw->m_writeLock, 1);
    Sem_init(&rw->m_turnstile, 1);
}

void rwlock_acquire_readlock(RwLock *rw) {
    Sem_wait(&rw->m_turnstile);
    Sem_post(&rw->m_turnstile);

    Sem_wait(&rw->m_lock);
    rw->m_readers++;
    if (rw->m_readers == 1) {
        Sem_wait(&rw->m_writeLock);
    }
    Sem_post(&rw->m_lock);
}

void rwlock_release_readlock(RwLock *rw) {
    Sem_wait(&rw->m_lock);
    rw->m_readers--;
    if (rw->m_readers == 0) {
        Sem_post(&rw->m_writeLock);
    }
    Sem_post(&rw->m_lock);
}

void rwlock_acquire_writelock(RwLock *rw) {
    Sem_wait(&rw->m_turnstile);
    Sem_wait(&rw->m_writeLock);
}

void rwlock_release_writelock(RwLock *rw) {
    Sem_post(&rw->m_turnstile);
    Sem_post(&rw->m_writeLock);
}

static int  num_readers = 0;
static int  num_writers = 0;
static int  read_loops  = 0;
static int  write_loops = 0;
static int  counter     = 0;
static long start_ms   = 0;
RwLock      mutex;

void *reader(void *arg) {
    int id = ((ThreadInfo *)arg)->m_id;
    int local = 0;
    usleep((useconds_t)(id * READ_HOLD_US / num_readers));
    for (int i = 0; i < read_loops; i++) {
        rwlock_acquire_readlock(&mutex);
        local = counter;
        usleep(READ_HOLD_US);
        rwlock_release_readlock(&mutex);
        printf("[%5ld ms] reader %d: read %d\n", current_time_ms() - start_ms, id, local);
    }
    printf("[%5ld ms] reader %d: done\n", current_time_ms() - start_ms, id);
    return NULL;
}

void *writer(void *arg) {
    int id = ((ThreadInfo *)arg)->m_id;
    usleep(10000);
    for (int i = 0; i < write_loops; i++) {
        long asked = current_time_ms();
        rwlock_acquire_writelock(&mutex);
        long waited = current_time_ms() - asked;
        int value = ++counter;
        usleep(WRITE_HOLD_US);
        rwlock_release_writelock(&mutex);
        printf("[%5ld ms] writer %d: wrote %d (waited %ld ms)\n",
               current_time_ms() - start_ms, id, value, waited);
        usleep(WRITE_GAP_US);
    }
    printf("[%5ld ms] writer %d: done\n", current_time_ms() - start_ms, id);
    return NULL;
}

int main(int argc, char** argv) {
    if (argc != 1 && argc != 5) {
        fprintf(stderr, "usage: %s [num_readers num_writers read_loops write_loops]\n",
                argv[0]);
        exit(1);
    }
    num_readers = argc == 5 ? atoi(argv[1]) : 3;
    num_writers = argc == 5 ? atoi(argv[2]) : 1;
    read_loops  = argc == 5 ? atoi(argv[3]) : 5;
    write_loops = argc == 5 ? atoi(argv[4]) : 3;
    CHECK(num_readers >= 0 && num_writers >= 0);

    pthread_t rp[num_readers + 1], wp[num_writers + 1];
    ThreadInfo rt[num_readers + 1], wt[num_writers + 1];

    rwlock_init(&mutex);
    start_ms = current_time_ms();
    printf("begin: %d readers x %d reads, %d writers x %d writes\n",
           num_readers, read_loops, num_writers, write_loops);

    for (int i = 0; i < num_readers; i++) {
        rt[i].m_id = i;
        Pthread_create(&rp[i], NULL, reader, &rt[i]);
    }
    for (int i = 0; i < num_writers; i++) {
        wt[i].m_id = i;
        Pthread_create(&wp[i], NULL, writer, &wt[i]);
    }
    for (int i = 0; i < num_readers; i++) Pthread_join(rp[i], NULL);
    for (int i = 0; i < num_writers; i++) Pthread_join(wp[i], NULL);

    printf("end: counter = %d\n", counter);
    return 0;
}
