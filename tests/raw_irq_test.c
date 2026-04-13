#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

#define IRQ_SRC 8
#define EIID 100
int main()
{
    printf("RAW APLIC INTERRUPT TEST\n");
    /* Disabling irq src for ROOT domain */
    aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, IRQ_SRC,
                         APLIC_SOURCECFG_SM_INACTIVE, false);

    /* Sending a MSI directly by writing to supervisor irq domain */
    aplic_conf_sourcecfg(L0_SIRQ_DOMAIN, IRQ_SRC,
                         APLIC_SOURCECFG_SM_DETACH, false);
    aplic_setie(L0_SIRQ_DOMAIN, 0, 0xFFFFFFFF);

    aplic_set_target(L0_SIRQ_DOMAIN, IRQ_SRC, 0, 0, EIID);
    aplic_setip(L0_SIRQ_DOMAIN, 0, 1 << IRQ_SRC);

    InterruptInfo *log = get_intr_log(EIID);

    /**
     * No interrupt should be generated as the sourcecfg register of root domain
     * has set this interrupt as disabled.
     */
    if (intr_history_count > 0 || log->eiid == EIID) {
        printf("Interrupt generated, even though parent sourcecfg is disabled!\n");
        return -1;
    }

    printf("Test passed!\n");
    return 0;
}
