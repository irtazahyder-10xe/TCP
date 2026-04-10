#include "mmio.h"
#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    InterruptInfo *log;
    char const test_str[] = "Hi there hello!\n";
    if (sizeof(test_str) > LOG_SIZE) {
        printf("String too long, max string size should be %d!\n",
               LOG_SIZE);
        return -1;
    }

    printf("EXTERNAL DEVICE INTERUPT TEST\n");

    /* The current UART has all interrupts disabled, enabling the received data and
     * transmitter holding register interrupt to 1 */
    mmio_write_byte(UART_ADDR, IER, 0x3);
    /* Uart0 generates interrupt number 10, observing it if is generated via MSI */
    aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, 10, APLIC_SOURCECFG_SM_EDGE_RISE, 0);
    aplic_set_target(ROOT_MIRQ_DOMAIN, 10, 0, 0, 10);

    /* UART0 should generate 1 interrupt per word */
    printf(test_str);

    while (1) {
        acquire_mutex((uintptr_t) &intr_history_count_mutex);
        if (intr_history_count >= sizeof(test_str) - 1) {
            break;
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
    }
    release_mutex((uintptr_t) &intr_history_count_mutex);

    for (int i = 0; i < sizeof(test_str); i++) {
        log = get_intr_log(0);
        if (!(log->eiid == 10 && log->mode == M)) {
            return -1;
        }
    }

    printf("Test Passed!\n");
    return 0;
}
