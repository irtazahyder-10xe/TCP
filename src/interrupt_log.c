#include "interrupt_log.h"

#include <stdint.h>

#include "uart.h"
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


InterruptInfo intr_history[LOG_SIZE];
uint64_t intr_history_count = 0;

void add_intr_log(EIIMode mode, uint64_t eiid, uint64_t hartid)
{
    if (intr_history_count > LOG_SIZE) {
        return;
    }

    intr_history[intr_history_count].mode = mode;
    intr_history[intr_history_count].eiid = eiid;
    intr_history[intr_history_count].hartid = hartid;
    intr_history_count++;
}

void clear_intr_log()
{
    intr_history_count = 0;
}

InterruptInfo *get_intr_log(uint64_t index)
{
    return (index < LOG_SIZE) ? &intr_history[index] : 0;
}

