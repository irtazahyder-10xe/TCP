#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

#define IRQ_SRC     1
#define SIRQ_COUNT  5

#ifdef GUESTS
#define VSIRQ_PER_GUEST 2
#define VSIRQ_BASE (IRQ_SRC + SIRQ_COUNT)
#define VSIRQ_COUNT (VSIRQ_PER_GUEST * GUESTS)
#endif

int main()
{
    printf("PRIVELEGE DELEGATION TEST\n");
    /**
     * All supervisor external interrupts would be dealt in the smode
     * trap handler, and all VS external interrupts would be dealt in
     * VS mode trap handler.
     */
    uint32_t eiid;

    /* Delegating IRQ_COUNT interrupts starting from IRQ_SRC to S mode */
    aplic_Nirq_delegate(IRQ_SRC, SIRQ_COUNT, 0);
    /* Sending Supervisor Interrupts */
    aplic_send_Nmsi(IRQ_SRC, SIRQ_COUNT, 0, 0);

    InterruptInfo *log;

    /**
     * Checking logs for supervisor interrupts and them being resovled in
     * S mode trap handler
     */
    printf("Testing S Mode Trap Delegation\n");
    for (eiid = IRQ_SRC; eiid < IRQ_SRC + SIRQ_COUNT; eiid++) {
        log = get_intr_log(eiid);
        if (!(log->mode == S && log->trap_mode == S)) {
            printf("S mode trap not delegated is S mode!\n");
            return -1;
        }
    }
    printf("Test passed!\n");

#ifdef GUESTS
    /* Sending Virtual Supervisor Interrupts */
    printf("Testing VS Mode Trap Delegation\n");
    uint32_t k, guest_idx, setip_mask;
    aplic_Nirq_delegate(VSIRQ_BASE, VSIRQ_COUNT, 0);
    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        for (eiid = 0; eiid < VSIRQ_PER_GUEST; eiid++) {
            k = IRQ_SRC + SIRQ_COUNT + eiid + (guest_idx - 1) * VSIRQ_PER_GUEST;
            aplic_set_target(L0_SIRQ_DOMAIN, k, 0, guest_idx, k);
        }
    }

    setip_mask = (1 << (VSIRQ_BASE + VSIRQ_COUNT)) - 1;
    setip_mask &= (uint32_t) ~((1 << (IRQ_SRC + SIRQ_COUNT)) - 1);

    aplic_setie(L0_SIRQ_DOMAIN, 0, setip_mask);
    aplic_setip(L0_SIRQ_DOMAIN, 0, setip_mask);

    /**
     * Checking logs for supervisor interrupts and them being resovled in
     * S mode trap handler
     */
    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        for (eiid = 0; eiid < VSIRQ_PER_GUEST; eiid++) {
            k = IRQ_SRC + SIRQ_COUNT + eiid + (guest_idx - 1) * VSIRQ_PER_GUEST;
            log = get_intr_log(k);
            if (!(log->mode == S && log->trap_mode == VS)) {
                return -1;
            }
        }
        /* VS level ecall is updates the VGEIN in S mode trap handler */
        __asm__ volatile ("ecall");
    }
    printf("Test Passed!\n");
#endif
    return 0;
}
