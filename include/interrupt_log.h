#include <stdint.h>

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

#define LOG_SIZE 10
extern InterruptInfo intr_history[LOG_SIZE];

void add_intr_log(EIIMode mode, uint64_t eiid, uint64_t hartid);

void clear_intr_log(void);

InterruptInfo *get_intr_log(uint64_t index);
