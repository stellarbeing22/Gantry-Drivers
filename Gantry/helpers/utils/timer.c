/* ============================================================
 * @file        timer.c
 * @brief       TIM2 delay and TIM3 PWM driver implementation
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   TIM2: prescaled to 1 MHz (1 µs/tick), free-running 16-bit counter.
 *         delay_us() polls CNT — no interrupts, no DMA.
 *
 *   TIM3: prescaled to 1 MHz, ARR = 20000 → 50 Hz PWM on CH1 (PA6).
 *         CCR1 controls pulse width in µs. Servo range: 1000–2000 µs.
 *
 * @note    At SYSCLK = 8 MHz (HSI, no PLL):
 *            PSC = (8000000 / 1000000) - 1 = 7
 *            Timer tick = 1 µs  ✓
 *          If SYSCLK changes, update the #define in timer.h only —
 *          the PSC expression here derives from it automatically.
 * ============================================================ */

#include "timer.h"


/* ============================================================
 *  PWM — TIM3
 * ============================================================ */

void pwm_init(void)
{
    RCC->APB1ENR |= (1 << 1);      // enable TIM3 clock (APB1ENR bit 1 — RM0008 §8.3.7)

    TIM3_CR1 = 0;                   // reset CR1 — ensure timer is off before config

    TIM3_PSC = (SYSCLK / 1000000) - 1; // prescaler → 1 MHz tick (1 µs resolution)
                                        // at 8 MHz: PSC = 7

    TIM3_ARR = 20000;               // auto-reload → 20 ms period → 50 Hz servo frequency

    TIM3_CCMR1  = 0;
    TIM3_CCMR1 |= (6 << 4);        // OC1M = 110: PWM mode 1 — output HIGH while CNT < CCR1 (RM0008 §15.4.7)
    TIM3_CCMR1 |= (1 << 3);        // OC1PE: preload enable — CCR1 writes latch on UEV, prevents mid-cycle glitch

    TIM3_CCR1 = 1500;               // default pulse: 1500 µs → 90° servo mid-position

    TIM3_CCER |= (1 << 0);         // CC1E: enable CH1 output on PA6 (RM0008 §15.4.9)

    TIM3_CR1 |= (1 << 7);          // ARPE: buffer ARR — safe to update period at runtime (RM0008 §15.4.1)

    TIM3_EGR = 1;                   // UG: force update event — latches PSC, ARR, CCR1 shadow registers
                                    // must be done before starting, otherwise first period is undefined

    TIM3_CR1 |= (1 << 0);          // CEN: start timer
}


/* ============================================================
 *  DELAY — TIM2
 * ============================================================ */

void delay_init(void)
{
    RCC->APB1ENR |= (1 << 0);          // enable TIM2 clock (APB1ENR bit 0 — RM0008 §8.3.7)

    TIM2_CR1 = 0;                       // stop and reset before config

    TIM2_PSC = (SYSCLK / 1000000) - 1; // prescaler → 1 MHz tick
                                        // at 8 MHz: PSC = 7

    TIM2_ARR = 0xFFFF;                  // max reload — free-running, wraps every 65.535 ms

    TIM2_CNT = 0;                       // reset counter to known state

    TIM2_CR1 |= (1 << 0);              // CEN: start timer
}


void delay_us(uint16_t US)
{
    /* 16-bit start snapshot — uint16_t matches TIM2_CNT width on F103.
     * Subtraction (TIM2_CNT - start) wraps correctly on counter overflow
     * since both operands are unsigned 16-bit. */
    volatile uint16_t start = TIM2_CNT;

    while ((TIM2_CNT - start) < US);

    /* NOTE: at SYSCLK = 8 MHz, function call + loop entry adds ~10 µs overhead.
     * Actual delay = US + ~10 µs. Do not use for timing below 20 µs.
     * To eliminate overhead: enable PLL → 72 MHz, or use DWT cycle counter. */
}


void delay_ms(uint16_t MS)
{
    while (MS--)
        delay_us(1000);     // 1000 × 1 µs = 1 ms (overhead accumulates — ~10 µs/call)
                            // for MS > 100, total error > 1 ms — acceptable for servo/stepper use
}