/* ============================================================
 * @file        servo.c
 * @brief       Servo driver implementation — pen lift control
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Maps degree angles to PWM pulse widths and writes directly
 *   to TIM3_CCR1. TIM3 is assumed to be running at 50 Hz with
 *   a 1 µs tick (configured by pwm_init() in timer.c).
 *
 *   Pulse mapping:
 *     pulse (µs) = SERVO_MIN + (angle / 180) × (SERVO_MAX - SERVO_MIN)
 *     0°   → 1000 µs
 *     90°  → 1500 µs
 *     180° → 2000 µs
 * ============================================================ */

#include "servo.h"


/* ============================================================
 *  PUBLIC FUNCTIONS
 * ============================================================ */

void servo_write_angle(uint8_t angle)
{
    if (angle > 180) angle = 180;   // clamp — uint8_t max is 255, servo range is 0–180

    /* linear map: angle [0, 180] → pulse width [SERVO_MIN, SERVO_MAX]
     * cast to uint32_t before multiply to prevent overflow:
     *   255 × 1000 = 255000 — exceeds uint16_t max (65535)             */
    uint16_t pulse = SERVO_MIN + ((uint32_t)angle * (SERVO_MAX - SERVO_MIN)) / 180;

    TIM3_CCR1 = pulse;  // write to shadow register — takes effect on next UEV (RM0008 §15.4.9)
}

void pen_up(void)
{
    servo_write_angle(SERVO_PEN_UP);
    delay_ms(150);  // TODO: tune — allow servo to physically reach position before gantry moves
}

void pen_down(void)
{
    servo_write_angle(SERVO_PEN_DOWN);
    delay_ms(150);  // TODO: tune — allow pen to contact surface before motion starts
}