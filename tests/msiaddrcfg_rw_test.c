#include "msiaddrcfg_rw_test.h"

#include <stdint.h>

#include "aplic.h"
#include "mmio.h"
#include "uart.h"

int msiaddrcfg_rw_test()
{
    aplic_init(IRQ_SRC_MAX);

    /* Reading root M interrupt domain registers */
    uintptr_t root_msicfgaddr = ROOT_MIRQ_DOMAIN;
    uintptr_t child_msicfgaddr = L0_MIRQ_DOMAIN;

    uintptr_t xmsicfgaddr_mmrs[4] = {
    APLIC_MMSICFGADDR, APLIC_MMSICFGADDRH,
    APLIC_SMSICFGADDR, APLIC_SMSICFGADDRH
    };

    /* Writing to non-root domain xmsicfgaddr MMR */
    uint32_t c_value = 0xdeadbeef, p_value;
    for (int i = 0; i < 4; i++) {
        mmio_write_word(child_msicfgaddr + xmsicfgaddr_mmrs[i], 0, c_value);

        if (mmio_read_word(child_msicfgaddr + xmsicfgaddr_mmrs[i], 0) !=
            c_value) {
            printf("Detected write to readonly child M domain xmsicfgaddr!\n");
            return -1;
        }
    }
    return 0;

    /* Reading non-root domain xmsicfgaddr MMR */
    for (int i = 0; i < 4; i++) {
        c_value = mmio_read_word(child_msicfgaddr + xmsicfgaddr_mmrs[i], 0);
        p_value = mmio_read_word(root_msicfgaddr + xmsicfgaddr_mmrs[i], 0);

        if (!(c_value & APLIC_xMSICFGADDRH_L &&
            (c_value == 0x80000000 || c_value == p_value))) {
            printf("%x does not match either %x or 0x80000000\n",
                   c_value, p_value);
            return -1;
        }
    }
    return 0;
}
