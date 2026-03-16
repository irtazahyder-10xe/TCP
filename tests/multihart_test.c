#include "multihart_test.h"

#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int multihart_test()
{
    InterruptInfo *log;
    uint32_t intrs = 10;
    uint32_t hart_idx, eiid, clrie_mask, setip_mask;

    uint32_t intr_src_base = (rand() % (IRQ_SRC_MAX - 11)) + 1;
    printf("Testing sending MSIs to hart 0: [%d, %d]\n",
           intr_src_base, intr_src_base + intrs);
    aplic_send_Nmsi(intr_src_base, intrs, 0, 0);
    for (eiid = intr_src_base; eiid < intr_src_base + intrs; eiid++) {
        log = get_intr_log(eiid);
        if (!log ||
            !(log->mode == M && log->eiid == eiid &&
            log->hartid == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    /* For testing multiple harts run `make run_vm HARTS = N` */
#ifdef HARTS
    /* Testing each hart induvidually */
    for (hart_idx = 1; hart_idx < HARTS; hart_idx++) {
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

        for (eiid = intr_src_base; eiid < intr_src_base + intrs; eiid++) {
            log = get_intr_log(eiid);
            if (!log ||
                !(log->mode == M && log->eiid == eiid &&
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

    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        aplic_set_target(ROOT_MIRQ_DOMAIN, hart_idx, hart_idx, 0, hart_idx + 1);
    }

    for (eiid = 0; eiid < HARTS + 1; eiid += 32) {
        clrie_mask = 0x0;
        if (eiid + 31 > HARTS) {
            clrie_mask |= (uint32_t) (-1UL << ((HARTS + 1) % 32));
        }
        printf("clrie[%d]: %x\n", eiid >> 5, clrie_mask);
        aplic_clrie(ROOT_MIRQ_DOMAIN, eiid >> 5, clrie_mask);
    }

    /**
     * Note that intrs and interrupt_log.h:LOG_SIZE are to be equvialent for this test to work
     * For this test case it is convinient to set it to 32, as that is the size of setip
     * and hence the number of simultaneous interrupts we can generate
     *
     * Limitation: As of now this test can test at max 95 harts (eiid of 96)
     * due to QEMU max intr sources
     */
    printf("Testing simultaneous multihart interrupts\n");
    for (hart_idx = 0; hart_idx < HARTS; hart_idx += intrs) {
        setip_mask = 0xFFFFFFFF;
        intrs = (!hart_idx) ? 31 : 32;
        if (hart_idx + intrs > HARTS) {
            setip_mask = (uint32_t) ((1UL << (HARTS + 1) % 32) - 1);
            intrs = (HARTS % 32) ? (HARTS % 32) : 1;
        }
        aplic_setip(ROOT_MIRQ_DOMAIN,
                    ((hart_idx + intrs) % IRQ_SRC_MAX) >> 5,
                    setip_mask);

        while (1) {
            acquire_mutex((uintptr_t) &intr_history_count_mutex);
            if (intr_history_count >= intrs) {
                break;
            }
            release_mutex((uintptr_t) &intr_history_count_mutex);
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
        for (eiid = hart_idx + 1; eiid < hart_idx + intrs + 1; eiid++) {
            log = get_intr_log(eiid);
            if (!log ||
                !(log->mode == M && log->eiid == eiid &&
                log->hartid == (eiid - 1))) {
                return -1;
            }
        }
        clear_intr_log();
    }
    printf("Passed!\n");
#endif /* ifdef HARTS */
    return 0;
}
