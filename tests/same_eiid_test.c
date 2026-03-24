#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    printf("SAME EIID TEST\n");
    /* Sending the same eiid at the same time, so only 1 interrupt is to be generated */
    aplic_set_target(ROOT_MIRQ_DOMAIN, 1, 0, 0, 1);
    aplic_set_target(ROOT_MIRQ_DOMAIN, 2, 0, 0, 1);
    aplic_setip(ROOT_MIRQ_DOMAIN, 0, 0x6);

    if (intr_history_count != 1) {
        return -1;
    }
    printf("Test Passed!\n");
    return 0;
}
