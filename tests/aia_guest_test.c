#include "aia_guest_test.h"

#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

#define GUESTS          5
#define INTR_PER_GUEST  2
#define INTR_COUNT      (GUESTS * INTR_PER_GUEST)

/* Function to enter VS mode */
static void init_imsic(uint64_t guest_files);

int aia_guest_test()
{
    init_imsic(GUESTS);
    aplic_Nirq_delegate(1, INTR_COUNT, 0);

    /* Assigning the eiid to be the same as the index of target register */
    for (uint32_t guest = 1; guest <= INTR_COUNT; guest += INTR_PER_GUEST) {
        for (uint32_t target_k = (guest - 1) * INTR_COUNT;
            target_k <= guest * INTR_COUNT; target_k++) {
            aplic_set_target(L0_SIRQ_DOMAIN, target_k, 0, guest, target_k + 1);
        }
    }

    aplic_setip(L0_SIRQ_DOMAIN, 1, 0x7fe);

    InterruptInfo *log;

    for (uint32_t eiid = 1; eiid <= INTR_COUNT; eiid++) {
        log = get_intr_log(eiid);
        if (!(log->mode == VS && log->eiid == eiid && log->hartid == 0)) {
            return -1;
        }
    }
    return 0;
}

static void init_imsic(uint64_t guest_files)
{
    /* Setting up Guest IMSIC files */
    for (uint64_t i = 1; i <= guest_files; i++) {
        __asm__ volatile(
            /* Setting VGEIN to select Gn IF */
            ".include \"startup/macro.S\"   \n\t"
            "li t0, 0x3f            \n\t"
            "slli t0, t0, 12        \n\t"
            "csrc hstatus, t0       \n\t"
            "mv t0, %0              \n\t"
            "slli t0, t0, 12        \n\t"
            "csrs hstatus, t0       \n\t"
            "li t0, 0x70            \n\t"
            /* Setting up eidelievery & eithreshold registers */
            "csrw vsiselect, t0     \n\t"
            "csrwi vsireg, 1        \n\t"
            "li t0, 0x72            \n\t"
            "csrw vsiselect, t0     \n\t"
            "csrwi vsireg, 0        \n\t"
            /* Setting up eie registers for IMSIC interrupt file */
            "li t0, EIE_ADDR_START  \n\t" 
            "li t1, EIE_ADDR_END    \n\t" 
            "li t2, -1              \n\t"
            "1:                     \n\t" 
            "csrw vsiselect, t0     \n\t"
            "csrw vsireg, t2        \n\t"
            "addi t0, t0, EIE_ADDR_OFFSET \n\t"
            "bltu t0, t1, 1b        \n\t"
            ::"r" (i): "t0", "t1", "t2");
    }

}
