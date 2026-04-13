#include "mmio.h"
#include "uart.h"

#include <stddef.h>

typedef enum InsnType {
    MSIREM_RD,
    MSIREM_WR,
    MSIREM_RDI,
    MSIREM_FENCE
} InsnType;

#define msirem_rd(rs1, rd)   ((rd << 7)  | (rs1 << 15) | 0x0000000b)
#define msirem_wr(rs2, rs1) ((rs2 << 20) | (rs1 << 15) | 0x0200100b)
#define msirem_rdi(imm, rd) (((imm & 0x0FFFUL) << 20) | (rd << 7)| 0x0000200b)
#define msirem_fence        0x400300b

#define a0 10
#define a1 11

#define MSIREM_ADDR 0x102000

uint64_t msirem_insn(uint64_t offset, uint64_t val, InsnType insn_type);

int main()
{
    printf("MSI REMAPPER TESTS!\n");

    /* Testing new CSR: Note we are in M Mode, all other
     * modes cause illegal instruction exception */
    uint64_t mmsirembase = 0;
    printf("Testing custom CSR!\n");
    __asm__ volatile("csrw 0x7C0, %1    \n\t"
                     "csrr %0, 0x7C0    \n\t"
                     : "=&r" (mmsirembase): "r" (MSIREM_ADDR)
                     : "memory");
    printf("Value written to custom CSR mmsirembase: 0x%x\n", mmsirembase);

    /* Testing manually writing to MSIREM MMIOs */
    printf("Testing Memory region rw!\n");
    mmio_write_double(mmsirembase, 1, 0xcafefacedeadbeef);

    /**
     * Testing if alias region works as intended
     * As DOORBELL is at 0x000, alias region maps to [0x008:0x0B0]
     * hence alias region of 0 -> 0x008
     */
    mmio_write_double(mmsirembase + 0x800, 1, 0x1234567890abcdef);
    printf("New Value: 0x%x\n", mmio_read_double(MSIREM_ADDR, 1));

    /* Testing new custom instructions */
    printf("Testing custom instructions\n");
    msirem_insn(1, 0xabcdefabcdefabcd, MSIREM_WR);
    msirem_insn(2, 0x1234567898765432, MSIREM_WR);
    printf("msirem.rd at [0x8]: %x\n", msirem_insn(1, 0, MSIREM_RD));
    printf("msirem.rdi at [0x10]: %x\n", msirem_insn(0x10, 0, MSIREM_RDI));
    msirem_insn(0, 0, MSIREM_FENCE);

    printf("Testing device reset functionality!\n");
    msirem_insn(5, 0xabcdefabcdefabcd, MSIREM_WR);
    printf("Old value msirem.rd at [0x28]: %x\n", msirem_insn(5, 0, MSIREM_RD));
    msirem_insn(7, 0x10, MSIREM_WR);
    printf("After reset msirem.rd at [0x28]: %x\n", msirem_insn(5, 0, MSIREM_RD));
    printf("After reset msirem.rd at [0x08]: %x\n", msirem_insn(1, 0, MSIREM_RD));
    return 0;
}

uint64_t msirem_insn(uint64_t offset, uint64_t val, InsnType insn_type) {
    /**
     * We have designated an address space to overwrite. That region
     * has both write and execute privileges, hence we can write
     * our custom instructions opcode there, jalr, and return.
     *
     * The output value of any function will always be stored in a0
     */
    uint64_t ret;
    uint32_t insn = 0;

    switch (insn_type) {
        case MSIREM_RD:
            /* rd = MSIREMAP[rs1] */
            insn = (uint32_t) msirem_rd(a1, a0);
            break;
        case MSIREM_WR:
            /* MSIREMAP[rs1] = rs2 */
            insn = (uint32_t) msirem_wr(a0, a1);
            break;
        case MSIREM_RDI:
            /* rd = MSIREMAP[imm] */
            insn = (uint32_t) msirem_rdi(offset, a0);
            break;
        case MSIREM_FENCE:
            insn = (uint32_t) msirem_fence;
            break;
    }

    __asm__ volatile ("fence.i                  \n\t"
                      "la t0, custom_rv_insn    \n\t"
                      "sw %3, 0(t0)             \n\t"
                      "addi sp, sp, -8          \n\t"
                      "sd ra, 0(sp)             \n\t"
                      "mv a0, %1                \n\t"
                      "mv a1, %2                \n\t"
                      "jalr t0                  \n\t"
                      "ld ra, 0(sp)             \n\t"
                      "addi sp, sp, 8           \n\t"
                      "mv %0, a0                \n\t"
                      : "=&r" (ret)
                      : "r" (val), "r" (offset), "r" (insn)
                      : "t0", "t1", "a0", "a1", "memory");

    return ret;
}
