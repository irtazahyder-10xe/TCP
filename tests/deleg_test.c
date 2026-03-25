#include <stdint.h>

#include "uart.h"
#include "aplic.h"
#include "interrupt_log.h"

int main()
{
    printf("CUSTOM DELEGATION TEST\n");
    InterruptInfo *log;
    uint32_t eiid;
    printf("\n========= SINGLE INTERRUPT TEST =========\n");
    aplic_send_msi(64, 0, 0, 64);
    log = get_intr_log(0);

    if (!log ||
        !(log->mode == M && log->eiid == 64ULL && log->hart_id == 0)) {
        return -1;
    }
    printf("Passed!\n");

    printf("\n========= MULTIPLE INTERRUPT TEST =========\n");
    aplic_send_Nmsi(30, 5, 0, 0);
    for (eiid = 30; eiid < 35; eiid++) {
        log = get_intr_log(eiid);
        if (!log ||
            !(log->mode == M && log->eiid == eiid && log->hart_id == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    printf("\n========= DELEGATION TEST =========\n");
    aplic_Nirq_delegate(50, 10, 0);
    aplic_Nirq_delegate(60, 5, 1);

    aplic_Nirq_delegate(50, 5, 0);
    aplic_Nirq_delegate(55, 5, 1);

    aplic_clrie(L0_SIRQ_DOMAIN, 1, (1UL << (61 % 32)));
    aplic_clrie(L1_MIRQ_DOMAIN, 1, (1UL << (53 % 32)));
    aplic_clrie(L1_SIRQ_DOMAIN, 1, (1UL << (57 % 32)));

    printf("\n========= MULTIPLE INTERRUPT TEST =========\n");
    uint64_t ROOT_intr[] = { 65, 66, 67, 68, 69 };
    uint64_t S1_0_intr[] = { 60, 62, 63, 64 };
    uint64_t M0_1_intr[] = { 50, 51, 52, 54 };
    uint64_t S1_1_intr[] = { 55, 56, 58, 59};
    int i;

    printf("\n~~~~~~~~~~~~~~~~\n"
           "Writing to Interrupt Domain \"M0_1\""
           "\n~~~~~~~~~~~~~~~~\n");
    aplic_send_Nmsi(50, 5, 0, 0);
    for (i = 0; i < 4; i++) {
        log = get_intr_log(M0_1_intr[i]);
        if (!log ||
            !(log->mode == M && log->eiid == M0_1_intr[i] &&
            log->hart_id == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    printf("\n~~~~~~~~~~~~~~~~\n"
           "Writing to Interrupt Domain \"S1_1\""
           "\n~~~~~~~~~~~~~~~~\n");
    aplic_send_Nmsi(55, 5, 0, 0);
    for (i = 0; i < 4; i++) {
        log = get_intr_log(S1_1_intr[i]);
        if (!log ||
            !(log->mode == S && log->eiid == S1_1_intr[i] &&
            log->hart_id == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    printf("\n~~~~~~~~~~~~~~~~\n"
           "Writing to Interrupt Domain \"S1_0\""
           "\n~~~~~~~~~~~~~~~~\n");
    aplic_send_Nmsi(60, 5, 0, 0);
    for (i = 0; i < 4; i++) {
        log = get_intr_log(S1_0_intr[i]);
        if (!log ||
            !(log->mode == S && log->eiid == S1_0_intr[i] &&
            log->hart_id == 0)) {
            return -1;
        }
    }
    clear_intr_log();
    printf("Passed!\n");

    printf("\n~~~~~~~~~~~~~~~~\n"
           "Writing to Interrupt Domain \"ROOT\""
           "\n~~~~~~~~~~~~~~~~\n");
    aplic_send_Nmsi(65, 5, 0, 0);
    for (i = 0; i < 5; i++) {
        log = get_intr_log(ROOT_intr[i]);
        if (!log ||
            !(log->mode == M && log->eiid == ROOT_intr[i] &&
            log->hart_id == 0)) {
            return -1;
        }
    }
    printf("Test Passed!\n");
    return 0;
}
