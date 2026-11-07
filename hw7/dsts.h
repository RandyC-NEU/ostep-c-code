#ifndef DST_H
#define DST_H

#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>

struct pthread_mutex_counter
{
    uint64_t m_counter;
    pthread_mutex_t m_lock;
};
typedef struct pthread_mutex_counter MutexCounter;

struct pthread_tagged_thread
{
    pthread_t m_thread;
    uint64_t id;
};
typedef struct pthread_tagged_thread IdThread;

struct increment_args
{
    MutexCounter* pCounter;
    int limit;
};
typedef struct increment_args IncrementThreadArgs;

MutexCounter* mutex_counter_construct(void);
void increment_mutex_counter(IncrementThreadArgs* arg);
void* increment_mutex_counter_thread(void* pThis);
void mutex_counter_destroy(MutexCounter** pThis);

#define CACHE_LINE_SIZE 64
struct approx_local_counter
{
    uint64_t m_counter;
    pthread_mutex_t m_lock;
    char m_pad[CACHE_LINE_SIZE - ((sizeof(uint64_t) + sizeof(pthread_mutex_t)) % CACHE_LINE_SIZE)];
};
typedef struct approx_local_counter ApproxLocalCounter;

struct approx_counter
{
    uint64_t m_global;
    pthread_mutex_t m_glock;
    ApproxLocalCounter* m_locals;
    int m_num_cpus;
    int m_threshold;
};
typedef struct approx_counter ApproxCounter;

struct approx_increment_args
{
    ApproxCounter* pCounter;
    uint64_t id;        /* used to pick a local counter: id % num_cpus */
    uint64_t num_incs;  /* how many increments this thread does */
};
typedef struct approx_increment_args ApproxIncrementThreadArgs;

ApproxCounter* approx_counter_construct(int threshold);
void approx_counter_update(ApproxCounter* pThis, uint64_t id, uint64_t amount);
void approx_counter_flush(ApproxCounter* pThis, uint64_t id);
uint64_t approx_counter_get(ApproxCounter* pThis);
void increment_approx_counter(ApproxIncrementThreadArgs* arg);
void* increment_approx_counter_thread(void* pThis);
void approx_counter_destroy(ApproxCounter** ppThis);

struct list_node
{
    int m_key;
    struct list_node* m_next;
};
typedef struct list_node ListNode;

struct mutex_list
{
    ListNode* m_head;
    pthread_mutex_t m_lock;
};
typedef struct mutex_list MutexList;

struct hoh_node
{
    int m_key;
    struct hoh_node* m_next;
    pthread_mutex_t m_lock;
};
typedef struct hoh_node HohNode;

struct hoh_list
{
    HohNode m_head;
};
typedef struct hoh_list HohList;

MutexList* mutex_list_construct(void);
bool mutex_list_insert(MutexList* pThis, int key);
bool mutex_list_lookup(MutexList* pThis, int key);
void mutex_list_destroy(MutexList** ppThis);

HohList* hoh_list_construct(void);
bool hoh_list_insert(HohList* pThis, int key);
bool hoh_list_lookup(HohList* pThis, int key);
void hoh_list_destroy(HohList** ppThis);

struct list_lookup_args
{
    void* pList;
    uint64_t id;
    uint64_t num_lookups;
    int key_range;
};
typedef struct list_lookup_args ListLookupThreadArgs;

void* mutex_list_lookup_thread(void* pThis);
void* hoh_list_lookup_thread(void* pThis);

#endif
