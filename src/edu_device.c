#include "edu_device.h"

#include <stdint.h>

#include "mmio.h"

void edu_raise_interrupt(uint32_t eiid)
{
    uintptr_t addr = EDU_MMIO_ADDR + EDU_IRQ_RAISE;
    mmio_write_word(addr, 0, eiid);
}

void edu_clear_interrupt(uint32_t eiid)
{
    uintptr_t addr = EDU_MMIO_ADDR + EDU_IRQ_ACK;
    mmio_write_word(addr, 0, eiid);
}

uint32_t edu_view_interrupt()
{
    uintptr_t addr = EDU_MMIO_ADDR + EDU_IRQ_STATUS;
    return mmio_read_word(addr, 0);
}
