#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    /* Multihart delegation test */
    printf("MULTIHART DELEGATION TEST\n");
    /**
     * We will have 5 harts, where each interrupt would be generated on each of those
     * harts in the specific interrupt domain.
     */
    aplic_Nirq_delegate(10, 10, 0);
    aplic_Nirq_delegate(20, 5, 1);

    aplic_Nirq_delegate(10, 5, 0);
    aplic_Nirq_delegate(15, 5, 1);

    uint32_t hart_idx;
    /* M0_1 IRQ DOMAIN sending Machine IMSIC on each hart */
    for (hart_idx = 0; hart_idx < 5; hart_idx++) {
        aplic_send_Nmsi(10 + hart_idx, 1, hart_idx, 0);
    }

    /* S1_1 IRQ DOMAIN sending Supervisor IMSIC on each hart */
    for (hart_idx = 0; hart_idx < 5; hart_idx++) {
        aplic_send_Nmsi(15 + hart_idx, 1, hart_idx, 0);
    }

    /* S1_0 IRQ DOMAIN sending Supervisor IMSIC on each hart */
    for (hart_idx = 0; hart_idx < 5; hart_idx++) {
        aplic_send_Nmsi(20 + hart_idx, 1, hart_idx, 0);
    }

    while (1) {
        acquire_mutex((uintptr_t) &intr_history_count_mutex);
        if (intr_history_count >= 15) {
            break;
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
    }
    release_mutex((uintptr_t) &intr_history_count_mutex);

    InterruptInfo *log;
    for (hart_idx = 0; hart_idx < 5; hart_idx++) {
        log = get_intr_log(hart_idx + 10);
        if (!(log->mode == M && log->hart_id == hart_idx)) {
            return -1;
        }

        log = get_intr_log(hart_idx + 15);
        if (!(log->mode == S && log->hart_id == hart_idx)) {
            return -1;
        }

        log = get_intr_log(hart_idx + 20);
        if (!(log->mode == S && log->hart_id == hart_idx)) {
            return -1;
        }
    }

    printf("Test passed!\n");
    return 0;
}
