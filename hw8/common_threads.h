#ifndef COMMON_THREADS_H
#define COMMON_THREADS_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef __APPLE__
#include <dispatch/dispatch.h>
#else
#include <semaphore.h>
#endif

// Linux kernel uses a lot of error-handling macros since most POSIX funcs use error codes
#define CHECK(expr)                                                         \
    do {                                                                    \
        if (!(expr)) {                                                      \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, \
                    #expr);                                                 \
            exit(1);                                                        \
        }                                                                   \
    } while (0)


// Adapted from threads-api OSTEP stubs

// Note: macOS does not implement unnamed POSIX semaphores, so
// I had AI help with this as I want to test my code on my macbook
#ifdef __APPLE__
typedef dispatch_semaphore_t Semaphore;

static inline void Sem_init(Semaphore *s, int value) {
    *s = dispatch_semaphore_create(value);
    CHECK(*s != NULL);
}
static inline void Sem_wait(Semaphore *s) {
    dispatch_semaphore_wait(*s, DISPATCH_TIME_FOREVER);
}
static inline void Sem_post(Semaphore *s) { dispatch_semaphore_signal(*s); }
#else // #endif __APPLE__
typedef sem_t Semaphore;

static inline void Sem_init(Semaphore *s, int value) {
    CHECK(sem_init(s, 0, value) == 0);
}
static inline void Sem_wait(Semaphore *s) { CHECK(sem_wait(s) == 0); }
static inline void Sem_post(Semaphore *s) { CHECK(sem_post(s) == 0); }
#endif // #endif __linux__

typedef void*(*ThreadFunc)(void*);

#define READ_HOLD_US    100000
#define WRITE_HOLD_US   50000
#define WRITE_GAP_US    20000
#define WRITER_DELAY_US 10000

typedef struct {
    Semaphore m_lock;
    Semaphore m_writeLock;
    Semaphore m_turnstile;
    int m_readers;
} RwLock;

typedef struct {
    int m_id;
    long m_maxWaitUs;
} ThreadInfo;

static inline void Pthread_create(pthread_t *t,
                                  const pthread_attr_t *attr,
                                  ThreadFunc fn,
                                  void *arg)
    { CHECK(pthread_create(t, attr, fn, arg) == 0); }

static inline void Pthread_join(pthread_t t, void **ret)
    { CHECK(pthread_join(t, ret) == 0); }

static inline long current_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000L + ts.tv_nsec / 1000L;
}
static inline long current_time_ms(void)
    { return current_time_us() / 1000L; }

#endif
