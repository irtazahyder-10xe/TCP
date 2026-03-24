#include "direct_mode_test.h"

#include "aplic.h"
#include "interrupt_log.h"

int direct_mode_test()
{
    /**
     * Testing basic interrupt sending to different harts in IDC
     */

    /* For testing with 5 harts ONLY */
    uint32_t hart_idx, base_incr, log_index;
    InterruptInfo *log;
    /* Enabling all hart_idx delivery modes */
    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        aplic_conf_IDC(ROOT_MIRQ_DOMAIN, hart_idx, 1, 0);
        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, 3 * hart_idx + 1, hart_idx, 6);
        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, 3 * hart_idx + 2, hart_idx, 4);
        aplic_set_target_DM(ROOT_MIRQ_DOMAIN, 3 * hart_idx + 3, hart_idx, 2);
    }

    aplic_setip(ROOT_MIRQ_DOMAIN, 0, ((1 << (HARTS * 3)) - 1) * 2);

    /**
     * Ensuring interrupts received based on given priority.
     *
     * As we know the highest priority interrupt received would be
     * `hart_idx + 3` then `hart_idx + 2` then finally `hart_idx + 1`,
     * base_incr is reduced to compare eiid.
     */
    while (1) {
        acquire_mutex((uintptr_t) &intr_history_count_mutex);
        if (intr_history_count >= HARTS * 3) {
            break;
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
    }

    log_index = 0;
    base_incr = 3;
    for (uint32_t intr_count = 0; intr_count < 3; intr_count++) {
        for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
            log = get_intr_log(log_index++);
            if (log->eiid != (3 * log->hartid + base_incr)) {
                return -1;
            }
        }
        base_incr--;
    }

    return 0;
}
