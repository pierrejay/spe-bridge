// boot_mode.cpp - see boot_mode.hpp. Sequence taken from ch32-usb-switcher.
#include "boot_mode.hpp"
#include "ch32_sdk.hpp"

namespace BootMode {

static void unlock()
{
    // Both keys: KEYR for FLASH in general, BOOT_MODEKEYR for the section switch.
    FLASH->KEYR          = FLASH_KEY1;
    FLASH->KEYR          = FLASH_KEY2;
    FLASH->BOOT_MODEKEYR = FLASH_KEY1;
    FLASH->BOOT_MODEKEYR = FLASH_KEY2;
}

void enterRomBootloader()
{
    unlock();
    FLASH->STATR = FLASH_STATR_BOOT_MODE;
    FLASH->CTLR  = CR_LOCK_Set;
    NVIC_SystemReset();
    while (1) { }
}

void disarm()
{
    if (!(FLASH->STATR & FLASH_STATR_BOOT_MODE)) return;   // the usual case: touch nothing
    unlock();
    FLASH->STATR = 0;
    FLASH->CTLR  = CR_LOCK_Set;
}

} // namespace BootMode
