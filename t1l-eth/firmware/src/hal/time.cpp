// time.cpp - TIM2-backed monotonic timebase (ch32fun).
#include "time.hpp"
#include "ch32_sdk.hpp"

namespace
{
volatile uint32_t g_millis = 0;
bool g_timeInitialized = false;
}

extern "C" void TIM2_IRQHandler(void) INTERRUPT_DECORATOR;
extern "C" void TIM2_IRQHandler(void)
{
    if ((TIM2->INTFR & TIM_UIF) != 0)
    {
        ++g_millis;
        TIM2->INTFR = static_cast<uint16_t>(~TIM_UIF);
    }
}

namespace Time {

void init()
{
    if (g_timeInitialized)
    {
        return;
    }

    RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
    TIM2->CTLR1 = 0;
    TIM2->PSC = static_cast<uint16_t>(FUNCONF_SYSTEM_CORE_CLOCK / 1000000u - 1u);
    TIM2->ATRLR = 999;
    TIM2->CNT = 0;
    TIM2->SWEVGR = TIM_UG;
    TIM2->INTFR = static_cast<uint16_t>(~TIM_UIF);
    TIM2->DMAINTENR = TIM_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CTLR1 = TIM_CEN;

    g_timeInitialized = true;
}

uint32_t millis()
{
    return g_millis;
}

uint32_t micros()
{
    // Rollover-safe (same fix as ch32-tapioca-probe 34d6eff): never steps back 1 ms.
    for (;;)
    {
        const uint32_t before = g_millis;
        uint32_t counter = TIM2->CNT;
        const bool updatePending = (TIM2->INTFR & TIM_UIF) != 0;
        const uint32_t after = g_millis;

        // The ISR ran during the sampling: retry.
        if (before != after) continue;

        if (updatePending)
        {
            // TIM2 wrapped but g_millis is not incremented yet: count the next ms.
            counter = TIM2->CNT;
            if (g_millis != before) continue;
            return (before + 1u) * 1000u + counter;
        }

        return before * 1000u + counter;
    }
}

} // namespace Time
