#include "raw_irq_test.h"

#include "aplic.h"
#include "interrupt_log.h"

#define IRQ_SRC 8
#define EIID 100
int raw_irq_test()
{
    /* Disabling irq src for ROOT domain */
    aplic_conf_sourcecfg(IRQ_SRC, ROOT_MIRQ_DOMAIN,
                         APLIC_SOURCECFG_SM_INACTIVE, false);

    /* Sending a MSI directly by writing to supervisor irq domain */
    aplic_conf_sourcecfg(IRQ_SRC, L0_SIRQ_DOMAIN,
                         APLIC_SOURCECFG_SM_DETACH, false);
    aplic_setie(L0_SIRQ_DOMAIN, 0, 0xFFFFFFFF);

    aplic_set_target(L0_SIRQ_DOMAIN, IRQ_SRC, 0, 0, EIID);
    aplic_setip(L0_SIRQ_DOMAIN, 0, 1 << IRQ_SRC);

    InterruptInfo *log = get_intr_log(EIID);

    /**
     * No interrupt should be generated as the sourcecfg register of root domain
     * has set this interrupt as disabled.
     */
    if (log->eiid == EIID) {
        return -1;
    }
    return 0;
}
