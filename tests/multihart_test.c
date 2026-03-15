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
#ifdef HARTS
    for (uint32_t hart_idx = 1; hart_idx < HARTS; hart_idx++) {
        intr_src_base = (rand() % (IRQ_SRC_MAX - 11)) + 1;
        printf("Testing sending MSIs to hart %d: [%d, %d]\n",
               hart_idx, intr_src_base, intr_src_base + intrs);
        aplic_send_Nmsi(intr_src_base, intrs, hart_idx, 0);
        /* Waiting for hart 1 to service all the interrupts */
        __asm__ volatile ("wfi");

        for (uint64_t i = 0; i < intrs; i++) {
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
#endif /* ifdef HARTS */
    return 0;
}
