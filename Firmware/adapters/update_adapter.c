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
 * this resets first and jumps from update_adapter_jump_if_requested(). */
void update_port_restart(void) {
    unlock_backup_registers();
    TAMP->BKP0R = UPDATE_REQUEST;
    NVIC_SystemReset();
}

void update_adapter_jump_if_requested(void) {
    unlock_backup_registers();
    if (TAMP->BKP0R != UPDATE_REQUEST) {
        return;
    }
    /* Cleared first, so that the next reset runs the firmware again. */
    TAMP->BKP0R = 0U;

    /* AN2606: dual-bank chips must map the bootloader at address 0 before jumping to it. */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_SYSCFG_REMAPMEMORY_SYSTEMFLASH();

    /* A vector table starts with the stack pointer, then the address to start at. */
    const uint32_t *const vectors = (const uint32_t *)SYSTEM_MEMORY_ADDRESS;
    void (*const start_bootloader)(void) = (void (*)(void))vectors[1];
    __set_MSP(vectors[0]);
    start_bootloader();
}
