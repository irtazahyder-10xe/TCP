#include <stdint.h>

#include "msiaddrcfg_rw_test.h"
#include "msi_priority_test.h"
#include "eithreshold_test.h"
#include "same_eiid_test.h"
#include "multihart_test.h"
#include "aia_guest_test.h"
#include "deleg_test.h"
#include "raw_irq_test.h"
#include "5harts_irq_deleg.h"
#include "direct_mode_test.h"
#include "uart.h"

void change_privilege(uint8_t priv_mode);

int main()
{
    int exit_status = 0;
    // exit_status = delegation_test();
    // exit_status = multihart_test();
    // exit_status = eithreshold_test();
    // exit_status = msiaddrcfg_rw_test();
    exit_status = aia_guest_test();
    // exit_status = msi_priority_test();
    // exit_status = raw_irq_test();
    // exit_status = same_eiid_test();
    // exit_status = multihart_multideleg_test();
    // exit_status = direct_mode_test();

    if (!exit_status) {
        printf("All tests have successfully passed!");
    } else {
        printf("Some test has failed!");
    }
    return 0;
}

void change_privilege(uint8_t priv_mode)
{
    __asm__ volatile ("mv a0, %0 \n\t" 
                      "call priv_change \n\t"
                      ::"r" (priv_mode): "a0"
                      );
}
