// main.cpp - USB MDIO master (Clause 22 + MMD) and 10BASE-T link policy.
#include <stdio.h>
#include "boot_mode.hpp"
#include "ch32_sdk.hpp"
#include "led_blinker.hpp"
#include "time.hpp"
#include "usb_cdc.hpp"

#include "link_policy.hpp"
#include "mdio_bridge.hpp"
#include "mdio_master.hpp"

// MDIO address of the 10/100 PHY, build flag -D ETH_PHY_ADDR=n. Default 1 on both boards:
// DP83825I (T1L ETH adapter) or DP83822 (V0 dongle) at 1, DP83TD510E at 0.
// Never point it at the DP83TD510E (PHYIDR2 0x0181): its register 4 is reserved.
// -1 = no link policy: a plain MDIO master that never writes on its own (bench tool). Not for a bridge in
// service: its 10/100 PHY would negotiate 100 Mbit/s and outrun the 10 Mbit/s SPE side.
#ifndef ETH_PHY_ADDR
#define ETH_PHY_ADDR 1
#endif
static_assert(ETH_PHY_ADDR >= -1 && ETH_PHY_ADDR <= 31,
              "ETH_PHY_ADDR must be a Clause-22 address (0..31), or -1 for no link policy");
#define LINK_POLICY (ETH_PHY_ADDR >= 0)

// Globals with constructors: ch32fun runs them only with -DCPLUSPLUS (see Makefile).
static UsbCdc           g_usb;                                           // also the printf sink
static LedBlinker       g_led(GPIOB, GPIO_Pin_12, RCC_APB2Periph_GPIOB); // PB12, active high
static Mdio::Master     g_mdio;                                          // bus owner, shared below
static Mdio::UsbBridge  g_mdioUsb(g_usb, g_mdio, &g_led);                // LED = console activity only
#if LINK_POLICY
static Mdio::LinkPolicy g_policy(g_mdio, ETH_PHY_ADDR);                  // 10/100 PHY kept at 10BASE-T
#endif

// printf -> USB-CDC: replaces ch32fun's weak no-op _write (FUNCONF_NULL_PRINTF).
// Bounded by `guard` so it cannot hang when the host is not reading.
extern "C" int _write(int fd, const char *buf, int size)
{
    (void)fd;
    int      sent  = 0;
    uint32_t guard = 0;
    while (sent < size && guard < 200000)
    {
        uint32_t n = g_usb.write((const uint8_t *)buf + sent, (uint32_t)(size - sent));
        sent += (int)n;
        g_usb.tick(Time::millis());
        if (n == 0) ++guard; else guard = 0;
    }
    return size;
}

int main(void)
{
    SystemInit();        // ch32fun: HSI 48 MHz, SysTick for Delay_Us/Delay_Ms
    BootMode::disarm();  // a bootloader request that never reached its reset stays one-shot
    Time::init();
    g_usb.init();
    g_led.init();

    // Let the host enumerate and open the port before the banner, pumping USB.
    uint32_t t0 = Time::millis();
    while (Time::millis() - t0 < 2000) g_usb.tick(Time::millis());

    g_mdio.begin();
    // '#' lines are informational: mdioctl drops them.
#if LINK_POLICY
    g_policy.begin(Time::millis());
    printf("# t1l-eth-fw ready (clause22+mmd), %u Hz, chip %08x, policy on phy %u\r\n",
           (unsigned)FUNCONF_SYSTEM_CORE_CLOCK, (unsigned)CHIP_ID_WORD, (unsigned)ETH_PHY_ADDR);
#else
    printf("# t1l-eth-fw ready (clause22+mmd), %u Hz, chip %08x, policy off\r\n",
           (unsigned)FUNCONF_SYSTEM_CORE_CLOCK, (unsigned)CHIP_ID_WORD);
#endif

    while (1)
    {
        uint32_t now = Time::millis();
        g_usb.tick(now);
        g_mdio.tick(now);      // progress the active MDIO request, if any
        g_mdioUsb.tick();      // console commands -> submit/respond
#if LINK_POLICY
        g_policy.tick(now);    // after the bridge: the console wins a same-tick race (the policy retries)
#endif
        g_led.tick();
    }
}
