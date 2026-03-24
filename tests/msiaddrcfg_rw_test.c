#include "msiaddrcfg_rw_test.h"

#include <stdint.h>

#include "aplic.h"
#include "mmio.h"
#include "uart.h"

#define SMIADDRCFGH_MASK    (APLIC_xMSICFGADDRH_BAPPN_MASK | \
                            (APLIC_xMSICFGADDRH_LHXS_MASK << \
                            APLIC_xMSICFGADDRH_LHXS_SHIFT))
int msiaddrcfg_rw_test()
{
    /* Reading root M interrupt domain registers */
    uintptr_t root_msicfgaddr = ROOT_MIRQ_DOMAIN;
    uintptr_t child_msicfgaddr = L0_MIRQ_DOMAIN;
    int exit_status = 0;

    uintptr_t xmsicfgaddr_mmrs[4] = {
        APLIC_MMSICFGADDR, APLIC_MMSICFGADDRH,
        APLIC_SMSICFGADDR, APLIC_SMSICFGADDRH
    };

    /* Writing to non-root domain xmsicfgaddr MMR */
    uint32_t c_value = 0xdeadbeef, p_value;
    for (int i = 0; i < 4; i++) {
        mmio_write_word(child_msicfgaddr + xmsicfgaddr_mmrs[i], 0, c_value);
        c_value = mmio_read_word(child_msicfgaddr + xmsicfgaddr_mmrs[i], 0);
        p_value = mmio_read_word(root_msicfgaddr + xmsicfgaddr_mmrs[i], 0);

        /**
         * Only reading value of APLIC_MMSICFGADDRH for child would return
         * 0x80000000.
         * All other MMRs should be all zeros
         */
        if (i == 1) {
            if (!(c_value & APLIC_xMSICFGADDRH_L &&
                (c_value == 0x80000000 ||
                 c_value == (APLIC_xMSICFGADDRH_L | p_value)))) {
                printf("Detected write to readonly child M domain mmsicfgaddrh!\n");
                printf("0x%x does not match either %x or 0x80000000\n",
                       (uint64_t) c_value, APLIC_xMSICFGADDRH_L | p_value);
                exit_status = -1;
            }
        } else {
            if (c_value != 0 && c_value != p_value) {
                printf("Detected write to readonly child M domain xmsicfgaddr!\n");
                printf("0x%x does not match either 0x%x or 0x00000000\n",
                       (uint64_t) c_value, (uint64_t) p_value);
                exit_status = -1;
            }
        }
    }

    /* Testing write to SMSIADDRCFGH */
    mmio_write_word(root_msicfgaddr + APLIC_SMSICFGADDRH, 0, 0xdeadbeef);
    p_value = mmio_read_word(root_msicfgaddr + APLIC_SMSICFGADDRH, 0);

    if (p_value != (0xdeadbeef & SMIADDRCFGH_MASK)) {
        printf("Invalid register value of SMSIADDRCFGH detected!\n"
               "Expected: 0x%x, Got: 0%x\n",
               0xdeadbeef & SMIADDRCFGH_MASK,
               (uint64_t) p_value);
        exit_status = -1;
    }

    /* Testing write to D bit of sourcecfg register when IDM is leaf */
    aplic_conf_sourcecfg(L0_MIRQ_DOMAIN, 1, 1, 1);
    if (mmio_read_word(L0_MIRQ_DOMAIN + 0x3004, 0) != 0) {
        printf("Invalid sourcecfg value at leaf interrupt domain!\n");
        exit_status = -1;
    }

    return exit_status;
}
