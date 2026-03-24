#include <stdint.h>
#include <stdbool.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"
#include "riscv_encoding.h"

uintptr_t *c_trap_handler(uint64_t hart_id, uint64_t mcause,
                          uint64_t mstatus, uintptr_t *mepc);
uintptr_t *c_s_trap_handler(uint64_t hart_id, uint64_t scause,
                            uint64_t sstatus, uintptr_t *sepc);

static void external_interrupt_handler(uint64_t hart_id, EIIMode exp_code)
{
    uint64_t eiid;
    EIIMode mode = exp_code;

#ifdef DIRECT_MODE
    uint32_t topi, best_prio = UINT32_MAX, prio, iforce;
    uintptr_t intr_domain = 0;
    for (uint8_t i = 0; i < IRQ_DOMAINS; i++) {
        topi = aplic_IDC_read_topi(irq_domain_table[i].base_addr,
                                   (uint32_t) hartid);

        iforce = aplic_IDC_read_iforce(irq_domain_table[i].base_addr,
                                  (uint32_t) hartid);

        /* Meaning we have spurious interrupt */
        if (!topi && iforce) {
            intr_domain = irq_domain_table[i].base_addr;
            break;
        }

        prio = topi & APLIC_IDC_TOPI_PRIO_MASK;
        if (topi && prio < best_prio) {
            best_prio = prio;
            intr_domain = irq_domain_table[i].base_addr;
        }
    }

    if (intr_domain) {
        eiid = aplic_IDC_read_claimi(intr_domain, (uint32_t) hartid);
        eiid >>= 16;
    } else {
        eiid = UINT64_MAX;
    }

#else
    switch (exp_code) {
    case S:
            __asm__ volatile ("csrrw %0, stopei, zero \n\t"
                              : "=r" (eiid):);
            break;
    case VS:
            __asm__ volatile ("csrrw %0, vstopei, zero \n\t"
                              : "=r" (eiid):);
            break;
    case M:
            __asm__ volatile ("csrrw %0, mtopei, zero \n\t"
                              : "=r" (eiid):);
            break;
    }
    eiid >>= 16;
#endif /* ifdef DIRECT_TEST */
    /* Sprurious interrupts in Direct Delivery mode will have special eiid of 0
     * which is not possible to exist in IMSIC case */
    add_intr_log(mode, eiid, hart_id);
}

static void exception_handler(uint64_t exp_code, uint64_t mstatus, uint64_t *mepc)
{
    printf("\n===========\n%s\nmcause: %d\n===========\n",
           "Exception",
           exp_code);
    /* Shutdown device if an exception takes place */
    __asm__ volatile ("li a0, 1\n\t"
                      "j end"
                      ::: "a0");
}

uintptr_t *c_trap_handler(uint64_t hart_id, uint64_t mcause,
                          uint64_t mstatus, uintptr_t *mepc)
{
    /* Extracting interrupt and exception code from mcause */
    bool is_interrupt = (mcause >> 63);
    uint64_t exp_code = (mcause & 0x7FFFFFFFFFFFFFFF);

    // printf("\n===========\n%s\nmcause: %d\n===========\n",
    //        is_interrupt ? "Interrupt" : "Exception",
    //        exp_code);

    if (is_interrupt && (9 <= exp_code && exp_code <= 11)) {
        external_interrupt_handler(hart_id, (EIIMode) exp_code);
    } else if (!is_interrupt) {
        exception_handler(exp_code, mstatus, mepc);
    }

    return mepc;
}

uintptr_t *c_s_trap_handler(uint64_t hart_id, uint64_t scause,
                            uint64_t sstatus, uintptr_t *sepc)
{
    /* Extracting interrupt and exception code from mcause */
    bool is_interrupt = (scause >> 63);
    uint64_t exp_code = (scause & 0x7FFFFFFFFFFFFFFF);

    // printf("\n===========\n%s\nmcause: %d\n===========\n",
    //        is_interrupt ? "Interrupt" : "Exception",
    //        exp_code);

    if (is_interrupt && (9 <= exp_code && exp_code <= 11)) {
        external_interrupt_handler(hart_id, (EIIMode) exp_code);
    } else if (!is_interrupt) {
        exception_handler(exp_code, sstatus, sepc);
    }

    return sepc;
}
