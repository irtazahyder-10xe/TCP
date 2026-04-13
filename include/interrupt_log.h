#include <stdint.h>

#define LOG_SIZE 32

typedef enum EIIMode {
    S = 9,
    VS,
    M
} EIIMode;

typedef struct InterruptInfo {
    EIIMode mode;
    uint64_t eiid;
    uint64_t hart_id;
    uint64_t guest_id;
    EIIMode trap_mode;
} InterruptInfo;

extern uint64_t intr_history_count;
extern uint64_t intr_history_count_mutex;

void acquire_mutex(uintptr_t mutex_addr);

void release_mutex(uintptr_t mutex_addr);

void srand(uint32_t seed);

uint32_t rand(void);

void add_intr_log(EIIMode mode, uint64_t eiid, uint64_t hart_id,
                  uint64_t guest_id, EIIMode trap_mode);

void clear_intr_log(void);

InterruptInfo *get_intr_log(uint64_t index);

int32_t linear_search(uint64_t eiid, uint64_t max_idx);
