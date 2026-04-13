#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"
#include "riscv_encoding.h"

#define EITHRESH_MAX 127
#define IRQ_SRC_BASE 33

int main()
{
    printf("EITHRESHOLD TEST\n");
    uint64_t eithresh;
    InterruptInfo *log;

    aplic_setie(L0_SIRQ_DOMAIN, 1, 0xFFFFFFFF);

    write_csr(siselect, 0x72);
    eithresh = read_csr(sireg);

    /**
     * If eithresh is 0, it means no interrupts ignored by IMSIC
     *
     * The bottle neck is the max eie[k] indirect register set.
     * For our current configuration we have all interrupts in
     * eie[0] & eie[2] set (0 < EIID < 128).
     */

    if (!eithresh) {
        printf("Testing maximum threshold EIID %d:\n", EITHRESH_MAX);
        aplic_send_msi(IRQ_SRC_BASE, 0, 0, EITHRESH_MAX);
        log = get_intr_log(EITHRESH_MAX);
        while (1) {
            acquire_mutex((uintptr_t) &intr_history_count_mutex);
            if (intr_history_count > 0) {
                break;
            }
            release_mutex((uintptr_t) &intr_history_count_mutex);
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
        printf("Test Passed!\n");
        eithresh = EITHRESH_MAX;
        clear_intr_log();
    }

    /* Shrinking eithresh and observing its effect */
    write_csr(siselect, 0x72);

    if (eithresh / 2 < 2) {
        printf("Later tests cannot be conducted as eithresh too small\n");
        return 0;
    }

    eithresh >>= 1;
    write_csr(sireg, eithresh);

    printf("Halving eithresh and sending interrupts to boundary of "
           "new range: EIIDs [%d, %d]\n", eithresh - 1, eithresh);
    aplic_set_target(ROOT_MIRQ_DOMAIN, IRQ_SRC_BASE,
                     0, 0, (uint32_t) eithresh - 1);
    aplic_set_target(ROOT_MIRQ_DOMAIN, IRQ_SRC_BASE + 1,
                     0, 0, (uint32_t) eithresh);

    /**
     * Sending EIID at boundary values of eithresh.
     *
     * For this case only 1 interrupt (with eiid eithresh - 1) should
     * generate interrupt.
     */
    aplic_setip(ROOT_MIRQ_DOMAIN, 1, 0x3);

    log = get_intr_log(eithresh);
    if (log->eiid == eithresh) {
        printf("Interrupt above eithreshold value GENERATED!\n");
        return -1;
    }

    log = get_intr_log(eithresh - 1);
    if (log->eiid != eithresh - 1) {
        printf("Interrupt below eithreshold value NOT GENERATED!\n");
        return -1;
    }

    printf("Test Passed!\n");

    return 0;
}
