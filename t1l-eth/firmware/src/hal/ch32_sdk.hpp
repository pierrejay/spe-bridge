// ch32_sdk.hpp - single C++ include point for ch32fun (CH32X035).
#pragma once

extern "C" {
#include "ch32fun.h"
}

// ch32fun exposes the X035 PIOC base address but not its register map (WCH's PIOC_SFR.h).
// Keep the subset this firmware uses here, next to the device definitions.
#define PIOC_SFR_BASE        PIOC_BASE
#define PIOC_SRAM_BASE       (SRAM_BASE + 0x4000u)
#define R8_SYS_CFG           (*reinterpret_cast<volatile uint8_t*>(PIOC_BASE + 0x1cu))

#define RB_MST_IO_EN1        0x08u
#define RB_MST_IO_EN0        0x04u
#define RB_MST_RESET         0x02u
#define RB_MST_CLK_GATE      0x01u

// WCH's peripheral library calls this block USBFSD; ch32fun uses USBFS.
#define USBFSD USBFS

// Unique chip ID word, what WCH's DBGMCU_GetCHIPID() returns.
#define CHIP_ID_WORD         (*reinterpret_cast<volatile uint32_t*>(0x1FFFF704u))
