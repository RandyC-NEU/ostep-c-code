#include "dsts.h"
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

MutexCounter* mutex_counter_construct(void)
{
    MutexCounter* pThis = malloc(sizeof(MutexCounter));
    if (pThis != NULL)
    {
        pThis->m_counter = 0;
        pthread_mutex_init(&pThis->m_lock, NULL);
    }
    return pThis;
}

void increment_mutex_counter(IncrementThreadArgs* arg)
{
    MutexCounter* pThis = arg->pCounter;
    int limit = arg->limit;
    while(1)
    {
        pthread_mutex_lock(&pThis->m_lock);
        if (pThis->m_counter < limit)
        {
            pThis->m_counter++;
            pthread_mutex_unlock(&pThis->m_lock);
        }
        else
        {
            pthread_mutex_unlock(&pThis->m_lock);
            return;
        }
    }
}

void* increment_mutex_counter_thread(void* pThis)
{
    increment_mutex_counter((IncrementThreadArgs*)pThis);
    return NULL;
}

void mutex_counter_destroy(MutexCounter** ppThis)
{
    if (ppThis != NULL)
    {
        if(*ppThis != NULL)
        {
            pthread_mutex_destroy(&(*ppThis)->m_lock);
        }
        free(*ppThis);
        *ppThis = NULL;
    }
}

ApproxCounter* approx_counter_construct(int threshold)
{
    ApproxCounter* pThis = malloc(sizeof(ApproxCounter));
    if (pThis == NULL)
    {
        return NULL;
    }

    long num_cpus = sysconf(_SC_NPROCESSORS_ONLN);
    pThis->m_num_cpus = (num_cpus > 0) ? (int)num_cpus : 1;
    pThis->m_threshold = threshold;
    pThis->m_global = 0;
    pthread_mutex_init(&pThis->m_glock, NULL);

    pThis->m_locals = malloc(pThis->m_num_cpus * sizeof(ApproxLocalCounter));
    if (pThis->m_locals == NULL)
    {
        pthread_mutex_destroy(&pThis->m_glock);
        free(pThis);
        return NULL;
    }
    for (int i = 0; i < pThis->m_num_cpus; ++i)
    {
        pThis->m_locals[i].m_counter = 0;
        pthread_mutex_init(&pThis->m_locals[i].m_lock, NULL);
    }
    return pThis;
}

void approx_counter_update(ApproxCounter* pThis, uint64_t id, uint64_t amount)
{
    ApproxLocalCounter* pLocal = &pThis->m_locals[id % pThis->m_num_cpus];

    pthread_mutex_lock(&pLocal->m_lock);
    pLocal->m_counter += amount;
    if (pLocal->m_counter >= (uint64_t)pThis->m_threshold)
    {
        pthread_mutex_lock(&pThis->m_glock);
        pThis->m_global += pLocal->m_counter;
        pthread_mutex_unlock(&pThis->m_glock);
        pLocal->m_counter = 0;
    }
    pthread_mutex_unlock(&pLocal->m_lock);
}

void approx_counter_flush(ApproxCounter* pThis, uint64_t id)
{
    ApproxLocalCounter* pLocal = &pThis->m_locals[id % pThis->m_num_cpus];

    pthread_mutex_lock(&pLocal->m_lock);
    pthread_mutex_lock(&pThis->m_glock);
    pThis->m_global += pLocal->m_counter;
    pthread_mutex_unlock(&pThis->m_glock);
    pLocal->m_counter = 0;
    pthread_mutex_unlock(&pLocal->m_lock);
}

uint64_t approx_counter_get(ApproxCounter* pThis)
{
    pthread_mutex_lock(&pThis->m_glock);
    uint64_t val = pThis->m_global;
    pthread_mutex_unlock(&pThis->m_glock);
    return val;
}

void increment_approx_counter(ApproxIncrementThreadArgs* arg)
{
    for (uint64_t i = 0; i < arg->num_incs; ++i)
    {
        approx_counter_update(arg->pCounter, arg->id, 1);
    }
    approx_counter_flush(arg->pCounter, arg->id);
}

void* increment_approx_counter_thread(void* pThis)
{
    increment_approx_counter((ApproxIncrementThreadArgs*)pThis);
    return NULL;
}

void approx_counter_destroy(ApproxCounter** ppThis)
{
    if (ppThis != NULL)
    {
        if (*ppThis != NULL)
        {
            for (int i = 0; i < (*ppThis)->m_num_cpus; ++i)
            {
                pthread_mutex_destroy(&(*ppThis)->m_locals[i].m_lock);
            }
            free((*ppThis)->m_locals);
            pthread_mutex_destroy(&(*ppThis)->m_glock);
        }
        free(*ppThis);
        *ppThis = NULL;
    }
}

MutexList* mutex_list_construct(void)
{
    MutexList* pThis = malloc(sizeof(MutexList));
    if (pThis != NULL)
    {
        pThis->m_head = NULL;
        pthread_mutex_init(&pThis->m_lock, NULL);
    }
    return pThis;
}

bool mutex_list_insert(MutexList* pThis, int key)
{
    ListNode* pNew = malloc(sizeof(ListNode));
    if (pNew == NULL)
    {
        return false;
    }
    pNew->m_key = key;

    pthread_mutex_lock(&pThis->m_lock);
    pNew->m_next = pThis->m_head;
    pThis->m_head = pNew;
    pthread_mutex_unlock(&pThis->m_lock);
    return true;
}

bool mutex_list_lookup(MutexList* pThis, int key)
{
    bool rc = false;
    pthread_mutex_lock(&pThis->m_lock);
    for (ListNode* pCurr = pThis->m_head; pCurr != NULL; pCurr = pCurr->m_next)
    {
        if (pCurr->m_key == key)
        {
            rc = true;
            break;
        }
    }
    pthread_mutex_unlock(&pThis->m_lock);
    return rc;
}

void mutex_list_destroy(MutexList** ppThis)
{
    if (ppThis != NULL)
    {
        if (*ppThis != NULL)
        {
            ListNode* pCurr = (*ppThis)->m_head;
            while (pCurr != NULL)
            {
                ListNode* pNext = pCurr->m_next;
                free(pCurr);
                pCurr = pNext;
            }
            pthread_mutex_destroy(&(*ppThis)->m_lock);
        }
        free(*ppThis);
        *ppThis = NULL;
    }
}

/* ---------------- Hand-over-hand list ---------------- */

HohList* hoh_list_construct(void)
{
    HohList* pThis = malloc(sizeof(HohList));
    if (pThis != NULL)
    {
        pThis->m_head.m_key = 0;
        pThis->m_head.m_next = NULL;
        pthread_mutex_init(&pThis->m_head.m_lock, NULL);
    }
    return pThis;
}

bool hoh_list_insert(HohList* pThis, int key)
{
    HohNode* pNew = malloc(sizeof(HohNode));
    if (pNew == NULL)
    {
        return false;
    }
    pNew->m_key = key;
    pthread_mutex_init(&pNew->m_lock, NULL);

    pthread_mutex_lock(&pThis->m_head.m_lock);
    pNew->m_next = pThis->m_head.m_next;
    pThis->m_head.m_next = pNew;
    pthread_mutex_unlock(&pThis->m_head.m_lock);
    return true;
}

bool hoh_list_lookup(HohList* pThis, int key)
{
    HohNode* pPrev = &pThis->m_head;
    pthread_mutex_lock(&pPrev->m_lock);

    HohNode* pCurr = pPrev->m_next;
    while (pCurr != NULL)
    {
        pthread_mutex_lock(&pCurr->m_lock);
        pthread_mutex_unlock(&pPrev->m_lock);

        if (pCurr->m_key == key)
        {
            pthread_mutex_unlock(&pCurr->m_lock);
            return true;
        }
        pPrev = pCurr;
        pCurr = pCurr->m_next;
    }
    pthread_mutex_unlock(&pPrev->m_lock);
    return false;
}

void hoh_list_destroy(HohList** ppThis)
{
    if (ppThis != NULL)
    {
        if (*ppThis != NULL)
        {
            HohNode* pCurr = (*ppThis)->m_head.m_next;
            while (pCurr != NULL)
            {
                HohNode* pNext = pCurr->m_next;
                pthread_mutex_destroy(&pCurr->m_lock);
                free(pCurr);
                pCurr = pNext;
            }
            pthread_mutex_destroy(&(*ppThis)->m_head.m_lock);
        }
        free(*ppThis);
        *ppThis = NULL;
    }
}

void* mutex_list_lookup_thread(void* pThis)
{
    ListLookupThreadArgs* arg = (ListLookupThreadArgs*)pThis;
    unsigned int seed = (unsigned int)arg->id + 1;
    for (uint64_t i = 0; i < arg->num_lookups; ++i)
    {
        (void)mutex_list_lookup((MutexList*)arg->pList, rand_r(&seed) % (2 * arg->key_range));
    }
    return NULL;
}

void* hoh_list_lookup_thread(void* pThis)
{
    ListLookupThreadArgs* arg = (ListLookupThreadArgs*)pThis;
    unsigned int seed = (unsigned int)arg->id + 1;
    for (uint64_t i = 0; i < arg->num_lookups; ++i)
    {
        (void)hoh_list_lookup((HohList*)arg->pList, rand_r(&seed) % (2 * arg->key_range));
    }
    return NULL;
}
