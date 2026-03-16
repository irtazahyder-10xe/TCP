#include <stdint.h>

#define LOG_SIZE 20

typedef enum EIIMode {
    S = 9,
    VS,
    M
} EIIMode;

typedef struct InterruptInfo {
    EIIMode mode;
    uint64_t eiid;
    uint64_t hartid;
} InterruptInfo;

extern uint64_t mutex;
extern uint64_t intr_history_count;

void acquire_mutex(uintptr_t mutex_addr);

void release_mutex(uintptr_t mutex_addr);

void srand(uint32_t seed);

uint32_t rand(void);

void add_intr_log(EIIMode mode, uint64_t eiid, uint64_t hartid);

void clear_intr_log(void);

InterruptInfo *get_intr_log(uint64_t index);
