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

void srand(uint32_t seed);

uint32_t rand(void);

void add_intr_log(EIIMode mode, uint64_t eiid, uint64_t hartid);

void clear_intr_log(void);

InterruptInfo *get_intr_log(uint64_t index);
