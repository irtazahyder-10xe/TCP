#include "aia_guest_test.h"

#include "uart.h"

/* Function to enter VS mode */
static void init_vs();

int aia_guest_test()
{
    init_vs();
    return 0;
}

__attribute__((naked))
static void init_vs()
{
    __asm__ volatile("li t0, (1 << 7) | (1 << 8)    \n\t"
                     "csrs hstatus, t0              \n\t"
                     "li t0, (1 << 8)               \n\t"
                     "csrs sstatus, t0              \n\t"
                     "la t0, 1f                     \n\t"
                     "csrw sepc, t0                 \n\t"
                     "sret                          \n\t"
                     "1:                            \n\t"
                     "ret                           \n\t"
                     ::: "t0");
}
