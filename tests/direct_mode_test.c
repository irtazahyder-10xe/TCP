#include "direct_mode_test.h"

#include "aplic.h"
#include "interrupt_log.h"
#include <stdint.h>

int direct_mode_test()
{
    /**
     * Testing basic interrupt sending to different harts in IDC
     */

    /* For testing with 5 harts ONLY */
    uint32_t hart_idx, base_incr;
    int32_t log_index, prev_log_index;
    InterruptInfo *log;

    /* Delegating interrupts to observe them in S mode */
    /* NOTE: Delegation is done considering the base M_S APLIC */
    aplic_Nirq_delegate(1, HARTS * 3, 0);

    /* Enabling all hart_idx delivery modes */
    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        aplic_conf_IDC(L0_SIRQ_DOMAIN, hart_idx, 1, 0);
        aplic_set_target_DM(L0_SIRQ_DOMAIN, 3 * hart_idx + 1, hart_idx, 6);
        aplic_set_target_DM(L0_SIRQ_DOMAIN, 3 * hart_idx + 2, hart_idx, 4);
        aplic_set_target_DM(L0_SIRQ_DOMAIN, 3 * hart_idx + 3, hart_idx, 2);
    }

    aplic_setip(L0_SIRQ_DOMAIN, 0, ((1 << (HARTS * 3)) - 1) * 2);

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

    /**
     * Checking interrupt for each hart and ensuring they are
     * in order (based on 3 bit masked priority).
     */
    for (hart_idx = 0; hart_idx < HARTS; hart_idx++) {
        prev_log_index = -1;
        for (base_incr = 3; base_incr > 0; base_incr--) {
            log_index = linear_search(3 * hart_idx + base_incr);
            if (log_index < 0 || log_index < prev_log_index) {
                return -1;
            }
            log = get_intr_log((uint32_t) log_index);

            if (log->mode != S) {
                return -1;
            }

            prev_log_index = log_index;
        }
    }
    return 0;
}
