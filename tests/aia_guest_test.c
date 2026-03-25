#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

#define INTR_PER_GUEST  2
#define INTR_COUNT      (GUESTS * INTR_PER_GUEST)

int main()
{
    printf("AIA GUEST TEST\n");
    /**
     * Basic test to show guest interrupts being generated and handled at
     * hart 0 Every time the VS trap is invoked, the trap handler checks
     * if there are any more interrupts within the given guest. If all
     * interrupts have been serviced, the s mode trap handler updates VGEIN.
     */
#ifdef GUESTS
    aplic_Nirq_delegate(1, INTR_COUNT, 0);
    aplic_setie(L0_SIRQ_DOMAIN, 0, (2 << INTR_COUNT) - 1);

    uint32_t guest_idx, k;
    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        for (uint32_t eiid = 1; eiid <= INTR_PER_GUEST; eiid++) {
            k = (guest_idx - 1) * INTR_PER_GUEST + eiid;
            aplic_set_target(L0_SIRQ_DOMAIN, k, 0, guest_idx, k);
        }
    }

    aplic_setip(L0_SIRQ_DOMAIN, 0, (2 << INTR_COUNT) - 1);

    while (1) {
        acquire_mutex((uintptr_t) &intr_history_count_mutex);
        if (intr_history_count >= INTR_COUNT) {
            break;
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
    }
    release_mutex((uintptr_t) &intr_history_count_mutex);

    InterruptInfo *log;

    if (intr_history_count < INTR_COUNT) {
        return -1;
    }

    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        for (uint32_t eiid = 1; eiid <= INTR_PER_GUEST; eiid++) {
            k = (guest_idx - 1) * INTR_PER_GUEST + eiid;
            log = get_intr_log(k);
            if (!(log->mode == VS && log->guest_id == guest_idx)) {
                printf("External Guest Interrupt not generated!\n");
                return -1;
            }
        }
    }
    printf("Test Passed!\n");
#else
    printf("No guests initialized, test exited!\n");
#endif
    return 0;
}
