#include "update_adapter.h"

#include "main.h"
#include "update_port.h"

/* Start of the ROM bootloader: ST AN2606, "STM32G47xxx/48xxx bootloader configuration". */
#define SYSTEM_MEMORY_ADDRESS (0x1FFF0000UL)
/* "BOOT", left in a register that keeps its value through a reset. */
#define UPDATE_REQUEST (0x424F4F54UL)

static void unlock_backup_registers(void) {
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    __HAL_RCC_RTCAPB_CLK_ENABLE();
}

/* Jumping from the running firmware would mean undoing the clocks, USB, CAN and interrupts, so
 * this resets first and jumps from update_adapter_on_start(). */
void update_port_restart(void) {
    unlock_backup_registers();
    TAMP->BKP0R = UPDATE_REQUEST;
    NVIC_SystemReset();
}

void update_adapter_on_start(void) {
    /* Both are zero after a real reset. If not, the bootloader's "go" command started the firmware
     * with its own settings still in place, so reset to start clean. */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    if (((SYSCFG->MEMRMP & SYSCFG_MEMRMP_MEM_MODE) != 0U) || (SCB->VTOR != 0U)) {
        NVIC_SystemReset();
    }

    unlock_backup_registers();
    if (TAMP->BKP0R != UPDATE_REQUEST) {
        return;
    }
    /* Cleared first, so that the next reset runs the firmware again. */
    TAMP->BKP0R = 0U;

    /* AN2606: dual-bank chips must map the bootloader at address 0 before jumping to it. */
    __HAL_SYSCFG_REMAPMEMORY_SYSTEMFLASH();

    /* A vector table starts with the stack pointer, then the address to start at. */
    const uint32_t *const vectors = (const uint32_t *)SYSTEM_MEMORY_ADDRESS;
    /* In assembly so that the compiler can't touch the stack between the two: with optimization
     * it frees this function's locals from the new stack. */
    __ASM volatile("msr msp, %0\n\t"
                   "bx %1" : : "r"(vectors[0]),
                   "r"(vectors[1]) : "memory");
    __builtin_unreachable();
}
