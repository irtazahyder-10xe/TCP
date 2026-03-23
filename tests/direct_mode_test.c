#include "direct_mode_test.h"

#include "aplic.h"
#include "edu_device.h"
#include "interrupt_log.h"

int direct_mode_test()
{
    /**
     * Testing basic interrupt sending to different harts in IDC
     */
    /* For testing with 5 harts only */
    uint32_t hart_idx;
    /* Enabling all hart_idx delivery modes */
    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        aplic_conf_IDC(ROOT_MIRQ_DOMAIN, hart_idx, 1, 0);
        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, hart_idx + 1, hart_idx, 10);
        aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, hart_idx + 1,
                             APLIC_SOURCECFG_SM_EDGE_RISE, 0);

        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, hart_idx + 2, hart_idx, 5);
        aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, hart_idx + 2,
                             APLIC_SOURCECFG_SM_EDGE_RISE, 0);

        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, hart_idx + 3, hart_idx, 15);
        aplic_conf_sourcecfg(ROOT_MIRQ_DOMAIN, hart_idx + 3,
                             APLIC_SOURCECFG_SM_EDGE_RISE, 0);
    }

    edu_raise_interrupt(1);
    edu_raise_interrupt(2);
    edu_raise_interrupt(3);

    InterruptInfo *log;

    /* Ensuring interrupts received based on given priority */
    uint32_t base_prio = 0;
    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        base_prio += 5;
        for (uint32_t intr_count = 1; intr_count <= 3; intr_count++) {
            log = get_intr_log(hart_idx * 3 + intr_count);
            if (log->eiid != base_prio) {
                return -1;
            }
        }
    }

    return 0;
}
