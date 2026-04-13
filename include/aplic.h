#include <stdint.h>
#include <stdbool.h>

/**
 * @name IMSIC Interrupt File addresses
 * @{
 */
#ifdef MSIREM
#define MACHINE_IF_ADDR     0x102000
#define SUPERVISOR_IF_ADDR  0x102000
#else
#define MACHINE_IF_ADDR     0x24000000
#define SUPERVISOR_IF_ADDR  0x28000000
#endif
/** @} */

/**
 * @name APLIC Interrupt Domain addresses
 * @note These are subjected to change when using different domain
 * configurations
 * @{
 */
#define ROOT_MIRQ_DOMAIN (0xc000000)
#define L0_MIRQ_DOMAIN (ROOT_MIRQ_DOMAIN + 0x4000)
#define L0_SIRQ_DOMAIN (0xd000000)
#define L1_MIRQ_DOMAIN (L0_MIRQ_DOMAIN + 0x4000)
#define L1_SIRQ_DOMAIN (L0_SIRQ_DOMAIN + 0x4000)
/** @} */

/**
 * @name APLIC Configuration Macros
 * APLIC MMR offsets, default values, and masks
 * @{
 */
#define APLIC_DOMAINCFG                0x0000
#define APLIC_DOMAINCFG_RDONLY         0x80000000
#define APLIC_DOMAINCFG_IE             (1 << 8)
#define APLIC_DOMAINCFG_DM             (1 << 2)
#define APLIC_DOMAINCFG_BE             (1 << 0)

#define APLIC_SOURCECFG_BASE           0x0004
#define APLIC_SOURCECFG_D              (1 << 10)
#define APLIC_SOURCECFG_CHILDIDX_MASK  0x000003ff
#define APLIC_SOURCECFG_SM_MASK        0x00000007
#define APLIC_SOURCECFG_SM_INACTIVE    0x0
#define APLIC_SOURCECFG_SM_INACTIVE    0x0
#define APLIC_SOURCECFG_SM_DETACH      0x1
#define APLIC_SOURCECFG_SM_EDGE_RISE   0x4
#define APLIC_SOURCECFG_SM_EDGE_FALL   0x5
#define APLIC_SOURCECFG_SM_LEVEL_HIGH  0x6
#define APLIC_SOURCECFG_SM_LEVEL_LOW   0x7

#define APLIC_MMSICFGADDR              0x1bc0
#define APLIC_MMSICFGADDRH             0x1bc4
#define APLIC_SMSICFGADDR              0x1bc8
#define APLIC_SMSICFGADDRH             0x1bcc

#define APLIC_xMSICFGADDRH_L           (1UL << 31)
#define APLIC_xMSICFGADDRH_HHXS_MASK   0x1f
#define APLIC_xMSICFGADDRH_HHXS_SHIFT  24
#define APLIC_xMSICFGADDRH_LHXS_MASK   0x7
#define APLIC_xMSICFGADDRH_LHXS_SHIFT  20
#define APLIC_xMSICFGADDRH_HHXW_MASK   0x7
#define APLIC_xMSICFGADDRH_HHXW_SHIFT  16
#define APLIC_xMSICFGADDRH_LHXW_MASK   0xf
#define APLIC_xMSICFGADDRH_LHXW_SHIFT  12
#define APLIC_xMSICFGADDRH_BAPPN_MASK  0xfff

#define APLIC_SETIP_BASE               0x1c00
#define APLIC_SETIPNUM                 0x1cdc

#define APLIC_CLRIP_BASE               0x1d00
#define APLIC_CLRIPNUM                 0x1ddc

#define APLIC_SETIE_BASE               0x1e00

#define APLIC_CLRIE_BASE               0x1f00

#define APLIC_TARGET_BASE              0x3004
#define APLIC_TARGET_HART_IDX_SHIFT    18
#define APLIC_TARGET_HART_IDX_MASK     0x3fff
#define APLIC_TARGET_GUEST_IDX_SHIFT   12
#define APLIC_TARGET_GUEST_IDX_MASK    0x3f
#define APLIC_TARGET_IPRIO_MASK        0xff
#define APLIC_TARGET_EIID_MASK         0x7ff

#define APLIC_IDC_BASE                 0x4000
#define APLIC_IDC_SIZE                 32
#define APLIC_IDC_IDELIVERY            0x00
#define APLIC_IDC_IFORCE               0x04
#define APLIC_IDC_ITHRESHOLD           0x08
#define APLIC_IDC_TOPI                 0x18
#define APLIC_IDC_TOPI_ID_SHIFT        16
#define APLIC_IDC_TOPI_ID_MASK         0x3ff
#define APLIC_IDC_CLAIMI               0x1c
/**
 * The specification defines this as base 8 bits, but QEMU uses only 3 bits
 * hence we are using the QEMU defined mask.
 */
#define APLIC_IDC_TOPI_PRIO_MASK       0x07
/** @} */

/**
 * @name Maximum IRQ Sources based on QEMU
 */
#define IRQ_SRC_MAX                    150

/**
 * @name Number of IRQ_DOMAINS
 */
#ifdef DELEG_CONF
#define IRQ_DOMAINS 5
#else
#define IRQ_DOMAINS 2
#endif

/**
 * TODO: Add to documentation
 */
typedef struct IrqDomain {
    char name[10]; /*< name in format <mode>_<child_idx>,<parent_idx>*/
    bool mmode;
    uintptr_t base_addr;
    int32_t parent_idx;
    uint32_t child_idx[IRQ_DOMAINS];
} IrqDomain;

extern IrqDomain irq_domain_table[IRQ_DOMAINS];

/**
 * @brief Initialize N irq sources for aplic
 *
 * @param irq_src_count Number of irq sources to initialize
 */
void aplic_init(uint32_t irq_src_count);

/**
 * @brief Sets interrupts to pending irq_domain based on bit_mask
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of setip[k] MMR to set
 * @param bit_mask 32-bit mask to set the 32 bit MMR setie[k]
 */
void aplic_setip(uintptr_t irq_domain, uint32_t k, uint32_t bit_mask);

/**
 * @brief Disables pending interrupt in irq_domain based on bit_mask
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of clrie[k] MMR to set
 * @param bit_mask 32-bit mask to set the 32 bit MMR clrip[k]
 */
void aplic_clrip(uintptr_t irq_domain, uint32_t k, uint32_t bit_mask);

/**
 * @brief Enables interrupt in irq_domain based on bit_mask
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of setie[k] MMR to set
 * @param bit_mask 32-bit mask to set the 32 bit MMR setie[k]
 */
void aplic_setie(uintptr_t irq_domain, uint32_t k, uint32_t bit_mask);

/**
 * @brief Disables interrupt in irq_domain based on bit_mask
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of clrie[k] MMR to set
 * @param bit_mask 32-bit mask to set the 32 bit MMR clrie[k]
 */
void aplic_clrie(uintptr_t irq_domain, uint32_t k, uint32_t bit_mask);

/**
 * @brief Sets target register for irq_domain for interrupt source k - 1
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of target[k] MMR to set or interrupt source
 * @param hart_index Target hart id
 * @param guest_index If hypervisor implemented, the target guest interrupt
 *                    file
 * @param eiid target[i] registers external interrupt ID shown when interrupt
 *             serviced.
 */
void aplic_set_target(uintptr_t irq_domain, uint32_t k, uint32_t hart_index,
                      uint32_t guest_index, uint32_t eiid);

/**
 * @brief Sets target register for irq_domain for interrupt source k - 1
 *        as based in direct delivery mode
 *
 * @param irq_domain Interrupt Domain address
 * @param k Index of target[k] MMR to set or interrupt source
 * @param hart_index Target hart id
 * @param iprio Priority of interrupt to be serviced
 */

void aplic_set_target_DM(uintptr_t irq_domain, uint32_t k,
                         uint32_t hart_index, uint32_t iprio);

/**
 * @brief Send irq_src as MSI to delegated IMSIC
 *
 * @param irq_src Interrupt source number
 * @param hart_index Target hart id
 * @param guest_index If hypervisor implemented, the target guest interrupt
 *                    file
 * @param eiid target[i] registers external interrupt ID shown when interrupt
 *             serviced.
 */
void aplic_send_msi(uint32_t irq_src, uint32_t hart_index,
                    uint32_t guest_index, uint32_t eiid);

/**
 * @brief Send N irq_src as MSI to delegated IMSIC
 *
 * @param base_irq_src Base interrupt source number
 * @param irq_count Number of interrupt requests to send. Interrupts in range
 *                  [base_irq_src, base_irq_src + irq_count) are sent as MSIs
 * @param hart_index Target hart id
 * @param guest_index If hypervisor implemented, the target guest interrupt
 *                    file
 *
 * @note eiid will be the same as the interrupt source number.
 * @warning the function only works for MSIs in the same domain. If MSIs of
 *          overlapping domains are used, only the domain containing
 *          base_irq_src would be configured.
 */
void aplic_send_Nmsi(uint32_t base_irq_src, uint32_t irq_count,
                     uint32_t hart_index, uint32_t guest_index);

/**
 * @brief Modify sourcecfg register for irq_src in irq_domain
 *
 * @param irq_domain Interrupt Domain address
 * @param irq_src Base interrupt source number
 * @param child_index_or_sm If D is true, field is read as child_index
 *                          of the interrupt domain irq is to be delegated.
 *                          If D is false, field is read as source_mode.
 * @param D Delegate interrupt
 *
 * @note eiid will be the same as the interrupt source number.
 */
void aplic_conf_sourcecfg(uintptr_t irq_domain, uint32_t irq_src,
                          uint32_t child_index_or_sm, bool D);

/**
 * @brief Modify IDC structure in case of direct delivery mode
 *
 * @param irq_domain Interrupt Domain address
 * @param hart_index Target hart id
 * @param idelivery 0 or 1, to disable/enable interrupt delivery
 * @param ithreshold Minimum priority for an interrupt to be signaled
 *        at hart.
 */
void aplic_conf_IDC(uintptr_t irq_domain, uint32_t hart_index,
                    uint32_t idelivery, uint32_t ithreshold);

/**
 * @brief Assert/Deassert iforce value in IDC
 *
 * @param irq_domain Interrupt Domain address
 * @param hart_index Target hart id
 * @param iforce Asserts interrupt until claimi is read.
 */
void aplic_IDC_write_iforce(uintptr_t irq_domain, uint32_t hart_index,
                      uint32_t iforce);

/**
 * @brief Reads value of iforce in IDC
 *
 * @param irq_domain Interrupt Domain address
 * @param hart_index Target hart id
 *
 * @return uint32_t value of iforce
 */
uint32_t aplic_IDC_read_iforce(uintptr_t irq_domain, uint32_t hart_idx);

/**
 * @brief Assert/Deassert iforce value in IDC
 *
 * @param irq_domain Interrupt Domain address
 * @param hart_index Target hart id
 *
 * @return uint32_t value of claimi
 */
uint32_t aplic_IDC_read_claimi(uintptr_t irq_domain, uint32_t hart_index);

/**
 * @brief Assert/Deassert iforce value in IDC
 *
 * @param irq_domain Interrupt Domain address
 * @param hart_index Target hart id
 *
 * @return uint32_t value of topi
 */
uint32_t aplic_IDC_read_topi(uintptr_t irq_domain, uint32_t hart_index);

/**
 * @brief Delegate N interrupts to child domain "child_index"
 *
 * @param base_irq_src Base interrupt source number
 * @param irq_count Number of interrupt requests to send. Interrupts in range
 *                  [base_irq_src, base_irq_src + irq_count) are sent as MSIs
 * @param child_index Child_index of the interrupt domain irq is to be delegated
 *
 * @note eiid will be the same as the interrupt source number.
 */
void aplic_Nirq_delegate(uint32_t base_irq_src, uint32_t irq_count,
                         uint32_t child_index);
