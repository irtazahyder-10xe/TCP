#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    printf("MSI PRIORITY TEST\n");
    uint32_t i;
    /**
     * Setting target registers with decreasing EIIDs and observing
     * if the EIIDs are resolved in the correct order.
     */
    for (i = 1; i <= 10; i++) {
        aplic_set_target(ROOT_MIRQ_DOMAIN, i, 0, 0, 11 - i);
    }

    aplic_setip(ROOT_MIRQ_DOMAIN, 0, 0x7fe);

    InterruptInfo *log;

    for (i = 0; i < 10; i++) {
        log = get_intr_log(i);
        if (log->eiid != (uint64_t) (i + 1)) {
            printf("EIID of lower priority generated before higher priority!\n");
            return -1;
        }
    }

    printf("Test passed!\n");
    return 0;
}
