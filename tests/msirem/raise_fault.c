#include "mmio.h"
#include "uart.h"
#include "aplic.h"

#include <stdint.h>
#include <stddef.h>

#define RING_BUFFER_MAX 3UL
uint64_t get_remapper_base(void);

__attribute__ ((aligned(4096)))
uint64_t fault_logger[1 << RING_BUFFER_MAX];

int main()
{
    printf("MSI FUNCTIONAL TESTS!\n");

    uint64_t mmsirembase = 0x102000;

    /* Updating sourcecfg for FAULT_IRQ (EIID = 100) */
    aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, 100,
                         APLIC_SOURCECFG_SM_EDGE_RISE, 0);
    aplic_set_target(ROOT_MIRQ_DOMAIN, 100, 0, 0, 100);

    /* Enabling device, immediately deasserting fault irq */
    mmio_write_double(mmsirembase, 7, 0x21);

    /* Enabling serial logger with verbose outputs */
    mmio_write_double(mmsirembase, 19, 0x3);

    /* Enabling Faults */
    mmio_write_double(mmsirembase, 3, 0x09);

    /* Setting up ring buffer */
    mmio_write_double(mmsirembase, 2, (RING_BUFFER_MAX << 52 | ((uintptr_t) (&fault_logger) >> 12) << 8));

    /* Manually writing to doorbell for testing, this should generate fault */
    mmio_write_double(mmsirembase, 0x000, 0x12345678);

    mmio_write_double(mmsirembase, 0x000, 0x90abcdef);
}
