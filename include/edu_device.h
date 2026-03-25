#include <stdint.h>
/* ======================= DO NOT USE ======================= */
/* THIS DOES NOT WORK, PCI ADDRESSES WORK DIFFERENTLY */
#define EDU_MMIO_ADDR   0x10100000

#define EDU_IRQ_STATUS  0x24
#define EDU_IRQ_RAISE   0x60
#define EDU_IRQ_ACK     0x64

/**
 * @brief raises interrupt based on given bitmask
 *
 * @param eiid interrupts identity/source number
 */
void edu_raise_interrupt(uint32_t eiid);

/**
 * @brief clears interrupt based on given bitmask
 *
 * @param eiid interrupts identity/source number
 */
void edu_clear_interrupt(uint32_t eiid);

/**
 * @brief values which raised the interrupt
 *
 * @param bitmask 32-bit bit mask to inform which interrupts to generate
 */
uint32_t edu_view_interrupt(void);
