// boot_mode.hpp - reboot into the CH32X035 USB ISP ROM without the BOOT button.
// FLASH_STATR_BOOT_MODE selects the ROM at the next reset and survives it. Sequence from
// ch32-usb-switcher (same as minichlink's HALT_MODE_GO_TO_BOOTLOADER).
#pragma once

namespace BootMode {

// Arm the bit and reset into the ROM bootloader. Does not return.
[[noreturn]] void enterRomBootloader();

// Clear a bit left armed by a request that never reached its reset. Call early at boot.
void disarm();

} // namespace BootMode
