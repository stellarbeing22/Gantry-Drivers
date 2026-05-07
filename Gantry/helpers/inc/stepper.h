/* ============================================================
 * @file        stepper.h
 * @brief       Stepper motor driver API for X/Y gantry axes
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Drives two DRV8825 stepper drivers (X on GPIOA, Y on GPIOB).
 *   Provides single-axis primitives (moveX, moveY) and coordinated
 *   2-axis motion (bresenham) used by the higher-level moveto/jogto API.
 *
 *   Call order on startup:
 *     1. delay_init()      — timer.h, required by all blocking moves
 *     2. initGPIO()        — configure all stepper and limit switch pins
 *     3. enableStepper()   — pull EN low to energise drivers
 *     4. home()            — establish (0, 0) reference before any move
 *
 * @note    All coordinate arguments are in raw steps.
 *          Physical distance depends on belt pitch, pulley teeth,
 *          and microstepping setting (MS0–MS2 pins).
 * ============================================================ */

#ifndef INC_STEPPER_H_
#define INC_STEPPER_H_

#include "plotter.h"


/* ============================================================
 *  INITIALISATION
 * ============================================================ */

/**
 * @brief   Initialise all GPIO pins for the gantry.
 *
 * Configures STEP, DIR, EN, MS0–MS2, and limit switch pins
 * for both axes using the modes defined in plotter.h.
 * Populates the GantryPins handle bundle.
 *
 * @note    Must be called before enableStepper() or any motion function.
 */
void initGPIO(void);

/**
 * @brief   Energise both stepper drivers (pull EN pins LOW).
 *
 * Drivers hold position after this call. Motors will be warm at rest —
 * call disableStepper() when idle for extended periods to reduce heat.
 */
void enableStepper(void);

/**
 * @brief   De-energise both stepper drivers (set EN pins HIGH).
 *
 * Motors lose holding torque. Position is not lost in software
 * (CurrentState.posX/Y unchanged) but physical position may drift.
 *
 * @note    Call before any long idle period to protect driver ICs.
 */
void disableStepper(void);


/* ============================================================
 *  LIMIT SWITCHES
 *  All switches are INPUT_PULLUP — returns true when triggered (LOW).
 * ============================================================ */

/**
 * @brief   Read X-axis minimum (home) limit switch.
 * @return  true if switch is triggered (pin LOW).
 */
bool x_min(void);

/**
 * @brief   Read X-axis maximum travel limit switch.
 * @return  true if switch is triggered (pin LOW).
 */
bool x_max(void);

/**
 * @brief   Read Y-axis minimum (home) limit switch.
 * @return  true if switch is triggered (pin LOW).
 */
bool y_min(void);

/**
 * @brief   Read Y-axis maximum travel limit switch.
 * @return  true if switch is triggered (pin LOW).
 */
bool y_max(void);


/* ============================================================
 *  SINGLE-AXIS PRIMITIVES
 * ============================================================ */

/**
 * @brief   Step the X-axis motor a fixed number of steps.
 *
 * Blocking. Pulses STEP pin with CurrentState.stepDelay between pulses.
 * Does not update CurrentState.posX — caller is responsible.
 *
 * @note    Does not check limit switches or stopFlag.
 *          Use moveto() or bresenham() for safe coordinated motion.
 *
 * @param   steps   Number of steps to move.
 * @param   dir     DIRECTION_POS or DIRECTION_NEG.
 */
void moveX(uint16_t steps, bool dir);

/**
 * @brief   Step the Y-axis motor a fixed number of steps.
 *
 * @param   steps   Number of steps to move.
 * @param   dir     DIRECTION_POS or DIRECTION_NEG.
 */
void moveY(uint16_t steps, bool dir);

/**
 * @brief   Set the step interval for all subsequent moves.
 *
 * Lower value = faster motion. Too low will cause missed steps.
 * Updated value is stored in CurrentState.stepDelay.
 *
 * @param   speed   Step delay in microseconds. Recommended: 500–2000.
 */
void setSpeed(uint16_t speed);


/* ============================================================
 *  COORDINATED MOTION
 *
 *  Call hierarchy:
 *    jogto → moveto → bresenham
 * ============================================================ */

/**
 * @brief   Move to an absolute step position using Bresenham interpolation.
 *
 * Checks stopFlag and all four limit switches on every step.
 * Updates CurrentState.posX and posY on completion.
 * Pen state is unchanged — caller must set pen before calling.
 *
 * @param   x   Target X in steps from home. Range: [0, X_MAX_STEPS].
 * @param   y   Target Y in steps from home. Range: [0, Y_MAX_STEPS].
 *
 * @return  true  if move completed successfully.
 * @return  false if aborted — stopFlag set, or limit switch triggered.
 */
bool moveto(int16_t x, int16_t y);

/**
 * @brief   Move relative to the current position.
 *
 * Computes target as (CurrentState.posX + dx, CurrentState.posY + dy)
 * and delegates to moveto(). Out-of-bounds targets are rejected.
 *
 * @param   dx  Step offset on X. Positive = DIRECTION_POS.
 * @param   dy  Step offset on Y.
 *
 * @return  true  on success.
 * @return  false if target is out of bounds, or motion aborted.
 */
bool jogto(int16_t dx, int16_t dy);

/**
 * @brief   Bresenham straight-line interpolation to an absolute position.
 *
 * Core motion primitive — drives both axes simultaneously to produce
 * a straight path. Called by moveto(); not typically called directly.
 *
 * Checks stopFlag and limit switches each step iteration.
 * Updates CurrentState.posX and posY as motion progresses.
 *
 * @param   x   Target X in steps.
 * @param   y   Target Y in steps.
 *
 * @return  true  if target reached.
 * @return  false if interrupted by stopFlag or limit switch.
 */
bool bresenham(int16_t x, int16_t y);


/* ============================================================
 *  HOMING
 * ============================================================ */

/**
 * @brief   Home both axes using limit switches.
 *
 * Sequence:
 *   1. Drive X toward x_min() at GO_HOME_SPEED until switch triggers.
 *   2. Back off HOME_COORDS steps.
 *   3. Zero CurrentState.posX.
 *   4. Repeat for Y axis.
 *
 * @note    Blocks until complete. Must be called before moveto() or jogto().
 *          Sets CurrentState.homed = true on success (if field exists).
 *
 * @return  true  if both axes homed successfully.
 * @return  false if stopFlag was set during homing.
 */
bool home(void);


#endif /* INC_STEPPER_H_ */