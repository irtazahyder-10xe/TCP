#include "aia_guest_test.h"

#include <stdint.h>

#include "aplic.h"
#include "interrupt_log.h"
#include "mmio.h"

#define GUESTS          5
#define INTR_PER_GUEST  2
#define INTR_COUNT      (GUESTS * INTR_PER_GUEST)

int aia_guest_test()
{
    __asm__ volatile(
        "li t0, 0x3f << 12  \n\t"
        "csrc hstatus, t0   \n\t"
        "li t0, 1 << 12     \n\t"
        "csrs hstatus, t0   \n\t"
        "csrsi vsstatus, 0x2 \n\t"
        "li t0, -2          \n\t"
        "li t0, 1 << 10     \n\t"
        "li t0, 1 << 9      \n\t"
        "csrs vsie, t0      \n\t"
        "csrs hie, t0       \n\t"
        "csrs hvip, t0"
        ::: "t0", "memory");

    __asm__ volatile("li t0, (1 << 7) | (1 << 8)    \n\t"
                     "csrs hstatus, t0              \n\t"
                     "li t0, (1 << 8)               \n\t"
                     "csrs sstatus, t0              \n\t"
                     "la t0, 1f                     \n\t"
                     "csrw sepc, t0                 \n\t"
                     "sret                          \n\t"
                     "1:                            \n\t"
    ::: "t0", "memory");

    __asm__ volatile(
        "li t0, 0x70    \n\t"
        "csrw siselect, t0 \n\t"
        "csrwi sireg, 1 \n\t"

        "li t0, 0x72 \n\t"
        "csrw siselect,  t0 \n\t"
        "csrw sireg, zero \n\t"

        "li t0, 0xc0 \n\t"
        "csrw siselect, t0 \n\t"
        "li t0, -2 \n\t"
        "csrw sireg, t0 \n\t"

        "li t0, 0x80 \n\t"
        "csrw siselect, t0 \n\t"
        "li t0, -2 \n\t"
        "csrw sireg, t0 \n\t"
        ::: "t0", "memory");
    // mmio_write_word(0x28001000, 0, 1);

    InterruptInfo *log;
    while (intr_history_count < 1);
    log = get_intr_log(1);
    return log->mode == VS ? 0 : -1;
}
