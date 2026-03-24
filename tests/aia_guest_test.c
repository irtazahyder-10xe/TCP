#include "aia_guest_test.h"

#include <stdint.h>

#include "aplic.h"
#include "interrupt_log.h"

#define GUESTS          5
#define INTR_PER_GUEST  2
#define INTR_COUNT      (GUESTS * INTR_PER_GUEST)

int aia_guest_test()
{
    /* Basic test to show guest interrupts being generated and handled at hart 0 */
    aplic_Nirq_delegate(1, GUESTS, 0);
    aplic_setie(L0_SIRQ_DOMAIN, 0, (2 << GUESTS) - 1);

    uint32_t guest_idx;
    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        aplic_set_target(L0_SIRQ_DOMAIN, guest_idx, 0, 1, guest_idx);
    }

    aplic_setip(L0_SIRQ_DOMAIN, 0, (2 << GUESTS) - 1);

    while (1) {
        acquire_mutex((uintptr_t) &intr_history_count_mutex);
        if (intr_history_count >= GUESTS) {
            break;
        }
        release_mutex((uintptr_t) &intr_history_count_mutex);
    }
    release_mutex((uintptr_t) &intr_history_count_mutex);

    InterruptInfo *log;

    if (intr_history_count < 5) {
        return -1;
    }

    for (guest_idx = 1; guest_idx <= GUESTS; guest_idx++) {
        log = get_intr_log(guest_idx);
        if (!(log->mode == VS && log->hartid == 0)) {
            return -1;
        }
    }
    return 0;
}
