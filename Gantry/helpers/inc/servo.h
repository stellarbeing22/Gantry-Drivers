/* ============================================================
 * @file        servo.h
 * @brief       Servo driver API for pen lift control
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Controls the pen-lift servo via TIM3 CH1 PWM (50 Hz, 1–2 ms pulse).
 *   Angles are mapped linearly: 0° → 1000 µs, 180° → 2000 µs.
 *
 * @note    pwm_init() from timer.h must be called before any function here.
 * ============================================================ */

#ifndef INC_SERVO_H_
#define INC_SERVO_H_

#include "plotter.h"


/* ============================================================
 *  SERVO CONFIGURATION
 * ============================================================ */

#define SERVO_MIN           1000    ///< Pulse width (µs) at 0°   — verify against your servo datasheet
#define SERVO_MAX           2000    ///< Pulse width (µs) at 180° — verify against your servo datasheet
#define SERVO_PEN_UP        180     ///< Angle (degrees) for pen-up position
#define SERVO_PEN_DOWN      90      ///< Angle (degrees) for pen-down position


/* ============================================================
 *  PUBLIC API
 * ============================================================ */

/**
 * @brief   Set servo to an absolute angle.
 *
 * Maps angle linearly to a pulse width between SERVO_MIN and SERVO_MAX,
 * then writes directly to TIM3_CCR1.
 *
 * @param   angle   Target angle in degrees. Clamped to [0, 180].
 */
void servo_write_angle(uint8_t angle);

/**
 * @brief   Lift the pen off the drawing surface.
 *
 * Equivalent to servo_write_angle(SERVO_PEN_UP).
 * Blocks for servo settle time before returning.
 */
void pen_up(void);

/**
 * @brief   Lower the pen onto the drawing surface.
 *
 * Equivalent to servo_write_angle(SERVO_PEN_DOWN).
 * Blocks for servo settle time before returning.
 */
void pen_down(void);


#endif /* INC_SERVO_H_ */