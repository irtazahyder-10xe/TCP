#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    printf("MULTIHART TEST\n");
    /**
     * Generating interrupts in random range on HART 0
     */
    InterruptInfo *log;
    uint32_t intrs = 10;
    uint32_t eiid;

    uint32_t intr_src_base = (rand() % (IRQ_SRC_MAX - 11)) + 1;
    printf("Testing sending MSIs to hart 0: [%d, %d]\n",
           intr_src_base, intr_src_base + intrs);
    aplic_send_Nmsi(intr_src_base, intrs, 0, 0);
    for (eiid = intr_src_base; eiid < intr_src_base + intrs; eiid++) {
        log = get_intr_log(eiid);
        if (!log ||
            !(log->mode == M && log->eiid == eiid &&
            log->hart_id == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Test Passed!\n");

    /* For testing multiple harts run `make run_vm HARTS = N` */
#if HARTS > 1
    printf("================ Multiple Hart Tests ================\n");
    /**
     * Generating interrupts in random range on other HARTS
     */
    uint32_t hart_idx, setip_mask;
    /* Testing each hart induvidually at random range of interrupts */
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
                log->hart_id == hart_idx)) {
                return -1;
            }
        }
        clear_intr_log();
        printf("Test Passed!\n");
    }

    /**
     * Assigning 1 interrupt to each hart, and triggerring multiple hart's
     * interrupt simultaenously.
     * The eiid would be hart_idx % 32 + 1 (wrapped around the range [1,32])
     * as setip[1] can take 32 values simultaneously.
     *
     * As valid interrupt eiid is in range [1,96], eiid [1, 32] will always be
     * valid interrupt sources as well.
     *
     * setip[0] is not used as it can only take 31 values
     */

    aplic_setie(ROOT_MIRQ_DOMAIN, 1, 0xFFFFFFFF);

    printf("Testing simultaneous multihart interrupts\n");
    for (hart_idx = 0; hart_idx < HARTS; hart_idx += intrs) {
        intrs = (HARTS - hart_idx) > 32 ? 32 : (HARTS - hart_idx);
        printf("HARTS: [%d, %d]\n", hart_idx, hart_idx + intrs - 1);

        for (eiid = 0; eiid < intrs; eiid++) {
            aplic_set_target(ROOT_MIRQ_DOMAIN, eiid + 32,
                             eiid + hart_idx, 0, eiid + 1);
        }

        setip_mask = (uint32_t) (intrs < 32 ? (1 << intrs) - 1 : -1);
        printf("setip: %x\n", setip_mask);

        aplic_setip(ROOT_MIRQ_DOMAIN, 1, setip_mask);

        while (1) {
            acquire_mutex((uintptr_t) &intr_history_count_mutex);
            if (intr_history_count >= intrs) {
                break;
            }
            release_mutex((uintptr_t) &intr_history_count_mutex);
        }

        release_mutex((uintptr_t) &intr_history_count_mutex);

        for (eiid = 0; eiid < intrs; eiid++) {
            log = get_intr_log(eiid + 1);
            if (!log ||
                !(log->mode == M && log->eiid == (eiid + 1) &&
                log->hart_id == (hart_idx + eiid))) {
                return -1;
            }
        }
        clear_intr_log();
    }
    printf("Test Passed!\n");
#endif /* ifdef HARTS */
    return 0;
}
