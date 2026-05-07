/* ============================================================
 * @file        timer.h
 * @brief       TIM2 delay and TIM3 PWM register map and API
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Provides two timer functions:
 *
 *   TIM2 — free-running 1 MHz counter used for blocking delays.
 *           Configured by delay_init(). 16-bit CNT, wraps every 65.535 ms.
 *
 *   TIM3 — 50 Hz PWM on CH1 (PA6) for servo pen lift.
 *           Configured by pwm_init(). CCR1 controls pulse width.
 *
 *   Register addresses are defined directly here (no CMSIS dependency).
 *   All addresses from RM0008 Rev 21, §28 (register map).
 *
 * @note    SYSCLK is set to 8 MHz (HSI, no PLL).
 *          If you switch to PLL / 72 MHz, update SYSCLK here — the
 *          prescaler in delay_init() and pwm_init() derives from it.
 *          At 8 MHz: delay_us() has ~10 µs overhead due to function
 *          call and loop entry cost. Do not use for sub-20 µs timing.
 * ============================================================ */

#ifndef UTILS_TIMER_H_
#define UTILS_TIMER_H_

#include "plotter.h"


/* ============================================================
 *  SYSTEM CLOCK
 * ============================================================ */

#define SYSCLK      8000000UL   ///< Core clock in Hz. HSI default — no PLL configured.
                                ///< UPDATE THIS if clock tree changes. Affects PSC in both timers.


/* ============================================================
 *  TIM2 REGISTER MAP
 *  Base address: 0x40000000  (RM0008 §28, Table 22)
 *  Bus: APB1
 *  Used for: blocking microsecond / millisecond delays
 * ============================================================ */

#define TIM2_CR1    (*(volatile uint32_t*)0x40000000)   ///< Control register 1  — CEN, ARPE, etc.       (RM0008 §15.4.1)
#define TIM2_SR     (*(volatile uint32_t*)0x40000010)   ///< Status register     — UIF (update int flag)  (RM0008 §15.4.5)
#define TIM2_CNT    (*(volatile uint32_t*)0x40000024)   ///< Counter value        — read for elapsed ticks (RM0008 §15.4.9)
#define TIM2_PSC    (*(volatile uint32_t*)0x40000028)   ///< Prescaler           — divides CK_CNT         (RM0008 §15.4.10)
#define TIM2_ARR    (*(volatile uint32_t*)0x4000002C)   ///< Auto-reload register — sets counter period   (RM0008 §15.4.11)


/* ============================================================
 *  TIM3 REGISTER MAP
 *  Base address: 0x40000400  (RM0008 §28, Table 22)
 *  Bus: APB1
 *  Used for: 50 Hz PWM on CH1 (PA6) — servo pen lift
 * ============================================================ */

#define TIM3_CR1    (*(volatile uint32_t*)0x40000400)   ///< Control register 1  — CEN, ARPE             (RM0008 §15.4.1)
#define TIM3_EGR    (*(volatile uint32_t*)0x40000414)   ///< Event generation    — UG bit forces shadow reg update (RM0008 §15.4.6)
#define TIM3_CCMR1  (*(volatile uint32_t*)0x40000418)   ///< Capture/compare mode register 1 — OC1M (PWM mode), OC1PE (preload) (RM0008 §15.4.7)
#define TIM3_CCER   (*(volatile uint32_t*)0x40000420)   ///< Capture/compare enable — CC1E enables CH1 output (RM0008 §15.4.9)
#define TIM3_PSC    (*(volatile uint32_t*)0x40000428)   ///< Prescaler                                    (RM0008 §15.4.10)
#define TIM3_ARR    (*(volatile uint32_t*)0x4000042C)   ///< Auto-reload — sets PWM period (20000 → 20 ms → 50 Hz) (RM0008 §15.4.11)
#define TIM3_CCR1   (*(volatile uint32_t*)0x40000434)   ///< Capture/compare register 1 — pulse width in µs (1000–2000 for servo) (RM0008 §15.4.13)


/* ============================================================
 *  PUBLIC API
 * ============================================================ */

/**
 * @brief   Initialise TIM2 as a free-running 1 MHz counter.
 *
 * Prescaler = (SYSCLK / 1000000) - 1, giving 1 µs per tick.
 * ARR = 0xFFFF — counter wraps every 65.535 ms.
 *
 * @note    Must be called once at startup before delay_us() or delay_ms().
 */
void delay_init(void);

/**
 * @brief   Initialise TIM3 CH1 (PA6) as 50 Hz PWM output for servo control.
 *
 * Prescaler → 1 MHz tick. ARR = 20000 → 20 ms period.
 * OC1 configured in PWM mode 1 with preload enabled.
 * CCR1 defaults to 1500 µs (servo mid-position / 90°).
 *
 * @note    PA6 must be configured as AF push-pull before calling.
 *          Write to TIM3_CCR1 directly after this to change servo position.
 */
void pwm_init(void);

/**
 * @brief   Blocking microsecond delay using TIM2 CNT polling.
 *
 * @warning At SYSCLK = 8 MHz, minimum reliable delay is ~20 µs due to
 *          function call and loop entry overhead (~10 µs at 8 MHz).
 *          Not suitable for sub-20 µs timing at this clock speed.
 *
 * @param   US  Delay in microseconds. Max: 65535.
 */
void delay_us(uint16_t US);

/**
 * @brief   Blocking millisecond delay built on delay_us().
 * @param   MS  Delay in milliseconds.
 */
void delay_ms(uint16_t MS);


#endif /* UTILS_TIMER_H_ */