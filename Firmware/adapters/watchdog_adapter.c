#include "watchdog_adapter.h"

#include "main.h"

/* Registers instead of the HAL driver, so that CubeMX has nothing to regenerate. Key and divider
 * codes: ST RM0440, "Independent watchdog". */
#define KEY_START (0xCCCCUL)
#define KEY_UNLOCK (0x5555UL)
#define KEY_REFRESH (0xAAAAUL)
#define DIVIDER (32UL)
#define DIVIDER_CODE (3UL)
#define TIMEOUT_MS (1000UL)
#define RELOAD (((LSI_VALUE / DIVIDER) * TIMEOUT_MS / 1000UL) - 1UL)

_Static_assert(RELOAD <= 0xFFFUL, "the reload register has 12 bits");

void watchdog_adapter_start(void) {
    /* Or stopping at a breakpoint would reset the board. */
    __HAL_DBGMCU_FREEZE_IWDG();

    IWDG->KR = KEY_START;
    IWDG->KR = KEY_UNLOCK;
    IWDG->PR = DIVIDER_CODE;
    IWDG->RLR = RELOAD;
}

void watchdog_adapter_refresh(void) {
    IWDG->KR = KEY_REFRESH;
}
