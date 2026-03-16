#include "multihart_test.h"

#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int multihart_test()
{
    InterruptInfo *log;
    uint32_t intrs = 10;

    uint32_t intr_src_base = (rand() % (IRQ_SRC_MAX - 11)) + 1;
    printf("Testing sending MSIs to hart 0: [%d, %d]\n",
           intr_src_base, intr_src_base + intrs);
    aplic_send_Nmsi(intr_src_base, intrs, 0, 0);
    for (uint64_t i = 0; i < intrs; i++) {
        log = get_intr_log(i);
        if (!log ||
            !(log->mode == M && log->eiid == (intr_src_base + i) &&
            log->hartid == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    /* For testing multiple harts run `make run_vm HARTS = N` */
// #ifdef HARTS
    uint32_t harts = 4;
    /* Testing each hart induvidually */
    uint32_t hart_idx, i;
    for (hart_idx = 1; hart_idx < harts; hart_idx++) {
        intr_src_base = (rand() % (IRQ_SRC_MAX - intrs)) + 1;
        printf("Testing sending MSIs to hart %d: [%d, %d]\n",
               hart_idx, intr_src_base, intr_src_base + intrs);
        aplic_send_Nmsi(intr_src_base, intrs, hart_idx, 0);

        while (1) {
            acquire_mutex((uintptr_t) &intr_history_count_mutex);
            if (intr_history_count >= intrs) {
                break;
            }
            release_mutex((uintptr_t) &intr_history_count_mutex);
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);

        for (i = 0; i < intrs; i++) {
            log = get_intr_log(i);
            if (!log ||
                !(log->mode == M && log->eiid == (intr_src_base + i) &&
                log->hartid == hart_idx)) {
                return -1;
            }
        }
        clear_intr_log();
        printf("Passed!\n");
    }

    /**
     * Assigning 1 interrupt to each hart, and triggerring multiple hart's interrupt simultaenously
     * The eiid would be hart_idx + 1
     * We need to wrap around as APLIC only supports max sources of 96
     */
    for (hart_idx = 0; hart_idx < harts; hart_idx++) {
        aplic_set_target(ROOT_MIRQ_DOMAIN, hart_idx, hart_idx, 0, hart_idx + 1);
    }

    aplic_clrie(ROOT_MIRQ_DOMAIN, 0, 0xFFFFFFE0);
    aplic_clrie(ROOT_MIRQ_DOMAIN, 1, 0xFFFFFFFF);
    aplic_clrie(ROOT_MIRQ_DOMAIN, 2, 0xFFFFFFFF);

    /**
     * Note that intrs and interrupt_log.h:LOG_SIZE are to be equvialent for this test to work
     * For this test case it is convinient to set it to 32, as that is the size of setip
     * and hence the number of simultaneous interrupts we can generate
     */
    intrs = LOG_SIZE;
    uint32_t setip_mask;
    for (hart_idx = 0; hart_idx < harts; hart_idx += 32) {
        setip_mask = 0xFFFFFFFF;
        if (hart_idx + 32 > harts) {
            setip_mask &= (uint32_t) ((1UL << (harts % 32)) - 1);
        }

        if (hart_idx == 0) {
            setip_mask <<= 1;
        }

        aplic_setip(ROOT_MIRQ_DOMAIN, hart_idx >> 5, setip_mask);

        while (1) {
            acquire_mutex((uintptr_t) &intr_history_count_mutex);
            if (intr_history_count >= intrs) {
                break;
            }
            release_mutex((uintptr_t) &intr_history_count_mutex);
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
        for (i = 0; i < intrs; i++) {
            log = get_intr_log(i);
            if (!log ||
                !(log->mode == M && log->eiid == (hart_idx + 1) &&
                log->hartid == hart_idx)) {
                return -1;
            }
            hart_idx++;
        }
        clear_intr_log();
    }
// #endif /* ifdef HARTS */
    return 0;
}
