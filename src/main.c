#include <stdint.h>

#include "deleg_test.h"
#include "uart.h"

void change_privilege(uint8_t priv_mode);

int main()
{
    if (!delegation_test()) {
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
