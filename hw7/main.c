#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sched.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/types.h>

#include "dsts.h"

#define NUM_EXPRS 5
static int thread_counts[NUM_EXPRS] = {1, 5, 10, 100, 500};

#define MEASURE_TIME(expression, clock_type, num_iters, ptr_double_accum)\
double __accum = 0;\
for(long __i = 0; __i < (num_iters); ++__i)\
{\
    struct timespec __time_before;\
    struct timespec __time_after;\
    (void)clock_gettime((clock_type), &__time_before);\
    expression;\
    (void)clock_gettime((clock_type), &__time_after);\
    __accum += (__time_after.tv_sec - __time_before.tv_sec) * 1e9\
             + (__time_after.tv_nsec - __time_before.tv_nsec);\
}\
*ptr_double_accum = (__accum / (double)(num_iters));\

static void calc_increment_rate_multiple_threads(void)
{
    static int increment_limit = 1e8;

    for (int i = 0; i < NUM_EXPRS; ++i)
    {
        IncrementThreadArgs arg = {0};
        arg.pCounter = mutex_counter_construct();
        arg.limit = increment_limit;

        double avg_time_to_hundred_mil = 0;
        int num_threads = thread_counts[i];
        pthread_t* threads = malloc(num_threads*sizeof(pthread_t));
        MEASURE_TIME(
            {
                arg.pCounter->m_counter = 0;
                for (int j = 0; j < num_threads; ++j)
                {
                    pthread_create(&threads[j], NULL, increment_mutex_counter_thread, (void*)&arg);
                }
                for (int j = 0; j < num_threads; ++j)
                {
                    pthread_join(threads[j], NULL);
                }
            },
            CLOCK_MONOTONIC_RAW,
            5,
            &avg_time_to_hundred_mil
        );
        printf("Counter value: %llu\n", arg.pCounter->m_counter);
        printf("Avg time to get to %d with %d threads: %lf\n\n", increment_limit, num_threads, avg_time_to_hundred_mil / 1e9);
        avg_time_to_hundred_mil = 0;
        free(threads);
        mutex_counter_destroy(&(arg.pCounter));
    }


}

#define APPROX_TOTAL_INCS 10000000ULL /* 1e7 total, split across threads */
#define APPROX_ITERS 3
#define NUM_THRESHOLDS 11
static int thresholds[NUM_THRESHOLDS] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024};

/* Runs one approximate counter experiment and returns the avg time in seconds.
 * The counter is built inside the timed loop so every iteration starts at 0 */
static double time_approx_counter(int num_threads, int threshold, uint64_t* pFinalValue)
{
    pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
    ApproxIncrementThreadArgs* args = malloc(num_threads * sizeof(ApproxIncrementThreadArgs));
    double avg_time = 0;

    MEASURE_TIME(
        {
            ApproxCounter* pCounter = approx_counter_construct(threshold);
            for (int j = 0; j < num_threads; ++j)
            {
                args[j].pCounter = pCounter;
                args[j].id = j;
                args[j].num_incs = APPROX_TOTAL_INCS / num_threads
                                 + ((j == 0) ? APPROX_TOTAL_INCS % num_threads : 0);
                pthread_create(&threads[j], NULL, increment_approx_counter_thread, (void*)&args[j]);
            }
            for (int j = 0; j < num_threads; ++j)
            {
                pthread_join(threads[j], NULL);
            }
            *pFinalValue = approx_counter_get(pCounter);
            approx_counter_destroy(&pCounter);
        },
        CLOCK_MONOTONIC_RAW,
        APPROX_ITERS,
        &avg_time
    );

    free(args);
    free(threads);
    return avg_time / 1e9;
}

void calc_approx_counter_threads_and_thresholds(void)
{
    uint64_t final_value = 0;
    long num_cpus = sysconf(_SC_NPROCESSORS_ONLN);

    printf("--- Varying threads (threshold = 1024, %llu total increments) ---\n", APPROX_TOTAL_INCS);
    for (int i = 0; i < NUM_EXPRS; ++i)
    {
        double secs = time_approx_counter(thread_counts[i], 1024, &final_value);
        printf("threads: %4d  time: %lf s  final value: %llu\n", thread_counts[i], secs, final_value);
    }

    printf("\n--- Varying threshold (threads = %ld, %llu total increments) ---\n", num_cpus, APPROX_TOTAL_INCS);
    for (int i = 0; i < NUM_THRESHOLDS; ++i)
    {
        double secs = time_approx_counter((int)num_cpus, thresholds[i], &final_value);
        printf("threshold: %4d  time: %lf s  final value: %llu\n", thresholds[i], secs, final_value);
    }
}

#define LIST_TOTAL_LOOKUPS 100000ULL /* split across threads */
#define LIST_ITERS 3
#define NUM_LIST_SIZES 4
#define NUM_LIST_THREAD_COUNTS 5
static int list_sizes[NUM_LIST_SIZES] = {10, 100, 1000, 10000};
static int list_thread_counts[NUM_LIST_THREAD_COUNTS] = {1, 2, 4, 8, 16};


static double time_list_lookups(void* pList, void* (*thread_fn)(void*), int num_threads, int list_size)
{
    pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
    ListLookupThreadArgs* args = malloc(num_threads * sizeof(ListLookupThreadArgs));
    double avg_time = 0;

    MEASURE_TIME(
        {
            for (int j = 0; j < num_threads; ++j)
            {
                args[j].pList = pList;
                args[j].id = j;
                args[j].key_range = list_size;
                args[j].num_lookups = LIST_TOTAL_LOOKUPS / num_threads
                                    + ((j == 0) ? LIST_TOTAL_LOOKUPS % num_threads : 0);
                pthread_create(&threads[j], NULL, thread_fn, (void*)&args[j]);
            }
            for (int j = 0; j < num_threads; ++j)
            {
                pthread_join(threads[j], NULL);
            }
        },
        CLOCK_MONOTONIC_RAW,
        LIST_ITERS,
        &avg_time
    );

    free(args);
    free(threads);
    return avg_time / 1e9;
}

void calc_list_lookup_perf(void)
{
    printf("--- %llu random lookups (about half miss) split across threads ---\n", LIST_TOTAL_LOOKUPS);
    for (int s = 0; s < NUM_LIST_SIZES; ++s)
    {
        int list_size = list_sizes[s];
        MutexList* pMutexList = mutex_list_construct();
        HohList* pHohList = hoh_list_construct();
        for (int k = 0; k < list_size; ++k)
        {
            mutex_list_insert(pMutexList, k);
            hoh_list_insert(pHohList, k);
        }

        printf("\nlist size: %d\n", list_size);
        for (int t = 0; t < NUM_LIST_THREAD_COUNTS; ++t)
        {
            int num_threads = list_thread_counts[t];
            double mutex_secs = time_list_lookups(pMutexList, mutex_list_lookup_thread, num_threads, list_size);
            double hoh_secs = time_list_lookups(pHohList, hoh_list_lookup_thread, num_threads, list_size);
            printf("threads: %2d  single lock: %lf s  hand-over-hand: %lf s\n", num_threads, mutex_secs, hoh_secs);
        }

        mutex_list_destroy(&pMutexList);
        hoh_list_destroy(&pHohList);
    }
}

static void locked_stack_test(void)
{
    assert(false && "Unimplemented");
}

static void lock_free_stack_test(void)
{
    assert(false && "Unimplemented");
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <question_number[2-6]>\n", argv[0]);
        exit(1);
    }

    long opt = strtol(argv[1], NULL, 10);
    switch (opt)
    {
        case 2:
        {
            calc_increment_rate_multiple_threads();
            break;
        }
        case 3:
        {
            calc_approx_counter_threads_and_thresholds();
            break;
        }
        case 4:
        {
            calc_list_lookup_perf();
            break;
        }
        case 5:
        {
            locked_stack_test();
            break;
        }
        case 6:
        {
            lock_free_stack_test();
            break;
        }
        default:
        {
            fprintf(stderr, "Invalid option: Choices are 2-6");
            exit(1);
        }

    }
}
