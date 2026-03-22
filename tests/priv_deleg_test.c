#include "priv_deleg_test.h"

#include "aplic.h"
#include "interrupt_log.h"
#include <stdint.h>

#define IRQ_SRC     1
#define IRQ_COUNT   1

#define MACHINE     3
#define SUPERVISOR  1

int priv_deleg_test()
{
    /**
     * Setting smode trap handler.
     * All supervisor external interrupts would be dealt in the
     * smode trap handler.
     */

    /* Delegating IRQ_COUNT interrupts starting from IRQ_SRC to S mode */
    aplic_Nirq_delegate(IRQ_SRC, IRQ_COUNT, 0);
    aplic_send_Nmsi(IRQ_SRC, IRQ_COUNT, 0, 0);
    aplic_send_Nmsi(IRQ_SRC + IRQ_COUNT, IRQ_COUNT, 0, 0);

    InterruptInfo *log;

    /* Checking logs for interrupts */
    for (int i = 1; i <= IRQ_COUNT; i++) {
        log = get_intr_log(1000 + IRQ_SRC);
        if (!(log->eiid == (1000 + IRQ_SRC) && log->mode == S &&
            log->hartid == 0)) {
            return -1;
        }

        log = get_intr_log((uint64_t) (IRQ_COUNT + i));
        if (!(log->eiid == (IRQ_COUNT + i) && log->mode == M &&
            log->hartid == 0)) {
            return -1;
        }
    }

    return 0;
}

__attribute__((naked))
void c_smode_trap_handler()
{
    /**
     * If we go to the c_smode_trap_handler, then the eiid in logger written
     * would be 1000 + original eiid.
     */
    __asm__ volatile (
        ".include \"startup/macro.S\"   \n\t"
        "PUSH_ALL               \n\t"
        "li a0, 9               \n\t"
        "csrrw a1, stopei, zero \n\t"
        "li t0, 1000            \n\t"
        "srli a1, a1, 16        \n\t"
        "add a1, a1, t0         \n\t"
        "li a2, 0               \n\t"
        "call add_intr_log      \n\t"
        "POP_ALL                \n\t"
        "sret                   \n\t"
    );
}
