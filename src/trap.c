#include <stdint.h>
#include <stdbool.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"
#include "riscv_encoding.h"

uintptr_t c_mmode_trap_handler(uint64_t hart_id, uint64_t mcause,
                               uint64_t mstatus, uintptr_t mepc);
uintptr_t c_smode_trap_handler(uint64_t hart_id, uint64_t scause,
                               uint64_t sstatus, uintptr_t sepc,
                               uint64_t guest_idx);
uintptr_t c_vsmode_trap_handler(uint64_t hart_id, uint64_t vscause,
                                uint64_t vsstatus, uintptr_t vsepc);

static void external_interrupt_handler(uint64_t hart_id, EIIMode exp_code,
                                       uint64_t guest_id, EIIMode trap_mode)
{
    uint64_t eiid;
    EIIMode mode = exp_code;

#ifdef DIRECT_MODE
    uint32_t topi, best_prio = UINT32_MAX, prio, iforce;
    uintptr_t intr_domain = 0;
    for (uint8_t i = 0; i < IRQ_DOMAINS; i++) {
        topi = aplic_IDC_read_topi(irq_domain_table[i].base_addr,
                                   (uint32_t) hart_id);

        iforce = aplic_IDC_read_iforce(irq_domain_table[i].base_addr,
                                  (uint32_t) hart_id);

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
        eiid = aplic_IDC_read_claimi(intr_domain, (uint32_t) hart_id);
        eiid >>= 16;
    } else {
        eiid = UINT64_MAX;
    }

#else
    switch (exp_code) {
    case S:
            __asm__ volatile ("csrrw %0, stopei, zero   \n\t"
                              : "=r" (eiid):);
            break;
    case VS:
            __asm__ volatile ("csrrw %0, vstopei, zero  \n\t"
                              : "=r" (eiid):);
            break;
    case M:
            __asm__ volatile ("csrrw %0, mtopei, zero   \n\t"
                              : "=r" (eiid):);
            break;
    default:
        eiid = 0;
    }
    eiid >>= 16;
#endif /* ifdef DIRECT_TEST */
    /* Sprurious interrupts in Direct Delivery mode will have special eiid of 0
     * which is not possible to exist in IMSIC case */
    add_intr_log(mode, eiid, hart_id, guest_id, trap_mode);
}

static void exception_handler(uint64_t exp_code, uint64_t mstatus, uintptr_t mepc)
{
    printf("\n===========\n%s\nmcause: %d\n===========\n",
           "Exception",
           exp_code);
    /* Shutdown device if an exception takes place */
    __asm__ volatile ("li a0, 1\n\t"
                      "j end"
                      ::: "a0");
}

#ifdef GUESTS
static void update_hstatus_VGEIN(uint64_t guest_idx){
    uint32_t tmp;
    __asm__ volatile ("csrr %0, vstopei \n\t"
                      : "=r" (tmp):);
    /* If no more pending interrupts in this guest, we update our guest */
    if (!tmp){
        guest_idx = (guest_idx + 1) % (GUESTS + 1);
        if (!guest_idx) {
            guest_idx = 1;
        }

        __asm__ volatile (
            "li t0, 0x3f << 12  \n\t"
            "csrc hstatus, t0   \n\t"
            "slli t0, %0, 12    \n\t"
            "csrs hstatus, t0   \n\t"
            :: "r" (guest_idx) : "t0", "memory");
    }
}
#endif /* ifdef GUESTS */

uintptr_t c_mmode_trap_handler(uint64_t hart_id, uint64_t mcause,
                                uint64_t mstatus, uintptr_t mepc)
{
    /* Extracting interrupt and exception code from mcause */
    bool is_interrupt = (mcause >> 63);
    uint64_t exp_code = (mcause & 0x7FFFFFFFFFFFFFFF);

    if (is_interrupt && (9 <= exp_code && exp_code <= 11)) {
        external_interrupt_handler(hart_id, (EIIMode) exp_code, 0, M);
    } else if (!is_interrupt) {
        exception_handler(exp_code, mstatus, mepc);
    }

    return mepc;
}

uintptr_t c_smode_trap_handler(uint64_t hart_id, uint64_t scause, 
                                uint64_t sstatus, uintptr_t sepc,
                                uint64_t guest_idx)
{
    /* Extracting interrupt and exception code from mcause */
    bool is_interrupt = (scause >> 63);
    uint64_t exp_code = (scause & 0x7FFFFFFFFFFFFFFF);

#ifdef PRIV_DELEG
#ifdef GUESTS
    if (scause == 10) {
        update_hstatus_VGEIN(guest_idx);
        return sepc + 4;
    }
#endif /* ifdef GUESTS */
#endif /* ifdef PRIV_DELEG */

    if (is_interrupt && (9 <= exp_code && exp_code <= 11)) {
        external_interrupt_handler(hart_id, (EIIMode) exp_code, guest_idx, S);
    } else if (!is_interrupt) {
        exception_handler(exp_code, sstatus, sepc);
    }

#ifdef GUESTS
    if (is_interrupt && exp_code == 10) {
        update_hstatus_VGEIN(guest_idx);
    }
#endif /* ifdef GUESTS */

    return sepc;
}

uintptr_t c_vsmode_trap_handler(uint64_t hart_id, uint64_t vscause,
                                uint64_t vsstatus, uintptr_t vsepc)
{
    /* Extracting interrupt and exception code from mcause */
    bool is_interrupt = (vscause >> 63);
    uint64_t exp_code = (vscause & 0x7FFFFFFFFFFFFFFF);

    if (is_interrupt && (9 <= exp_code && exp_code <= 11)) {
        external_interrupt_handler(hart_id, (EIIMode) exp_code, 0, VS);
    } else if (!is_interrupt) {
        exception_handler(exp_code, vsstatus, vsepc);
    }
    return vsepc;
}
