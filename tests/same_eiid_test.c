#include "same_eiid_test.h"

#include "aplic.h"
#include "interrupt_log.h"

int same_eiid_test()
{
    aplic_set_target(ROOT_MIRQ_DOMAIN, 1, 0, 0, 1);
    aplic_set_target(ROOT_MIRQ_DOMAIN, 2, 0, 0, 1);
    aplic_setip(ROOT_MIRQ_DOMAIN, 0, 0x6);

    InterruptInfo *log = get_intr_log(0);
    if (log->eiid != 1) {
        return -1;
    }

    log = get_intr_log(1);
    if (log->eiid != 1) {
        return -1;
    }

    return 0;
}
