#include "interrupt_log.h"

#include <stdint.h>

#include "uart.h"
/* ================ MUTEX ================ */
uint64_t intr_history_count_mutex = 0;

void acquire_mutex(uintptr_t mutex_addr)
{
    uint64_t *addr = (uint64_t *) mutex_addr;
    __asm__ volatile ("li t0, 1                 \n\t"
                      "1:                       \n\t"
                      "ld t1, %0                \n\t"
                      "bnez t1, 1b              \n\t"
                      "amoswap.d.aq t1, t0, %0  \n\t"
                      "bnez t1, 1b"
                      ::"A" (*addr):"memory", "t1", "t0");
}

void release_mutex(uintptr_t mutex_addr)
{
    uint64_t *addr = (uint64_t *) mutex_addr;
    __asm__ volatile ("amoswap.d.rl zero, zero, %0"
                      ::"A" (*addr):"memory");
}

/* ================ RAND ================ */
/* Parameters for random number generator using LCG */
#define RAND_MAX    (1 << 30)
static uint32_t _seed;

void srand(uint32_t seed)
{
    _seed = seed;
}

uint32_t rand()
{
    _seed = (uint32_t) (_seed * 1103515245UL + 12345UL);
    // Return high-order bits, which are much more "random"
    return (_seed >> 16) & 0x7FFF; 
}

/* ================ LOG ================ */
InterruptInfo intr_history[LOG_SIZE];
uint64_t intr_history_count;

void add_intr_log(EIIMode mode, uint64_t eiid,
                  uint64_t hartid, uint64_t guestid)
{
    acquire_mutex((uintptr_t) &intr_history_count_mutex);
    if (intr_history_count >= LOG_SIZE) {
        release_mutex((uintptr_t) &intr_history_count_mutex);
        return;
    }
#ifdef PRIORITY_BASED_INDEX
    /* Acts like a stack, saving the most recent interrupt first */
    intr_history[intr_history_count].mode = mode;
    intr_history[intr_history_count].eiid = eiid;
    intr_history[intr_history_count].hartid = hartid;
    intr_history[intr_history_count].guestid = 0;
#else
    intr_history[eiid % LOG_SIZE].mode = mode;
    intr_history[eiid % LOG_SIZE].eiid = eiid;
    intr_history[eiid % LOG_SIZE].hartid = hartid;
    intr_history[eiid % LOG_SIZE].guestid = guestid;
#endif
    intr_history_count++;
    release_mutex((uintptr_t) &intr_history_count_mutex);
}

void clear_intr_log()
{
    acquire_mutex((uintptr_t) &intr_history_count_mutex);
    intr_history_count = 0;
    release_mutex((uintptr_t) &intr_history_count_mutex);
}

int32_t linear_search(uint64_t eiid, uint64_t max_idx) {
    for (int32_t i = 0; i < max_idx; i++) {
        if (intr_history[i].eiid == eiid) {
            return i;
        }
    }
    return -1;
}

InterruptInfo *get_intr_log(uint64_t eiid)
{
#ifdef PRIORITY_BASED_INDEX
    return &intr_history[eiid];
#else
    return &intr_history[eiid % LOG_SIZE];
#endif /* ifdef PRIORITY_BASED_INDEX */
}

