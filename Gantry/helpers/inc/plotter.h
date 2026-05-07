/* ============================================================
 * @file        plotter.h
 * @brief       Top-level include and shared definitions for the pen plotter firmware
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Central header for the ESP32 / STM32F103RB drawing machine.
 *   Defines the pin map, machine state struct, and GPIO handle
 *   bundle for the full gantry (2× NEMA17 + servo pen lift).
 *
 *   Include hierarchy (include this file, not its children directly):
 *     plotter.h
 *       ├── servo.h
 *       ├── stepper.h
 *       ├── uart.h
 *       └── timer.h
 *
 * @note    PIN assignments in PINS_t are provisional — marked TODO.
 *          Verify against schematic before hardware bring-up.
 * ============================================================ */

#ifndef INC_PLOTTER_H_
#define INC_PLOTTER_H_

#include <stm32f103xx.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>


/* ============================================================
 *  GLOBAL FLAGS
 * ============================================================ */

extern volatile bool stopFlag;  ///< Emergency stop — set from UART ISR, polled by motion functions


/* ============================================================
 *  PIN CONFIGURATION
 * ============================================================ */

#define STEPPER_PIN_MODE    GPIO_OUT_PP_2       ///< Push-pull 2 MHz output for STEP/DIR/EN pins
#define STEPPER_LIM_MODE    GPIO_IN_PU_PD       ///< Input with pull-up/pull-down for limit switches
#define SERVO_MODE          GPIO_OUT_ALTFN_PP_2 ///< Alternate function push-pull for TIM3 PWM output

#define STEPPER_X_PORT      GPIOA               ///< GPIO port for X-axis stepper signals
#define STEPPER_Y_PORT      GPIOB               ///< GPIO port for Y-axis stepper signals


/* ============================================================
 *  MOTION CONFIGURATION
 * ============================================================ */

#define DIRECTION_POS       1                   ///< Logic level for positive axis direction
#define DIRECTION_NEG       0                   ///< Logic level for negative axis direction

#define GO_HOME_SPEED       800                 ///< Step delay (µs) during homing — slow for reliability
#define HOME_COORDS         100                 ///< Backoff distance in steps after limit switch triggers

#define X_MAX_STEPS         2000                ///< Software travel limit on X axis (steps from home)
#define Y_MAX_STEPS         2000                ///< Software travel limit on Y axis (steps from home)


/* ============================================================
 *  PIN MAP
 *
 *  TODO: values are provisional — assign from schematic.
 *  NOTE: X and Y share the same pin numbers on different ports
 *        (GPIOA for X, GPIOB for Y) so duplicate enum values are
 *        intentional — they index into their respective port's ODR.
 * ============================================================ */

/**
 * @brief   Logical pin assignments for all gantry peripherals.
 *
 * X-axis signals live on STEPPER_X_PORT (GPIOA).
 * Y-axis signals live on STEPPER_Y_PORT (GPIOB).
 * Servo and limit switches share ports — confirm with schematic.
 */
typedef enum
{
    /* --- X-axis stepper (GPIOA) --- */
    PIN_X_DIR   = GPIO_Pin_0,  ///< X direction signal
    PIN_X_STEP  = GPIO_Pin_1,  ///< X step pulse
    PIN_X_EN    = GPIO_Pin_2,  ///< X driver enable (active LOW on DRV8825)

    /* --- Y-axis stepper (GPIOB) --- */
    PIN_Y_DIR   = GPIO_Pin_0,  ///< Y direction signal — same number as X, different port
    PIN_Y_STEP  = GPIO_Pin_1,  ///< Y step pulse
    PIN_Y_EN    = GPIO_Pin_2,  ///< Y driver enable

    /* --- X-axis microstepping (GPIOA) --- */
    X_micro0    = GPIO_Pin_3,  ///< MS1 — see DRV8825 truth table for step resolution
    X_micro1    = GPIO_Pin_4,  ///< MS2
    X_micro2    = GPIO_Pin_5,  ///< MS3

    /* --- Y-axis microstepping (GPIOB) --- */
    Y_micro0    = GPIO_Pin_3,  ///< MS1
    Y_micro1    = GPIO_Pin_4,  ///< MS2
    Y_micro2    = GPIO_Pin_5,  ///< MS3

    /* --- Servo (TIM3 CH1 via AF) --- */
    PIN_SERVO   = GPIO_Pin_10, ///< PWM output to servo signal wire (50 Hz, 1–2 ms pulse)

    /* --- Limit switches (INPUT_PULLUP, active LOW) --- */
    PIN_X__MIN  = GPIO_Pin_11, ///< X-axis home / minimum travel switch
    PIN_X__MAX  = GPIO_Pin_12, ///< X-axis maximum travel switch
    PIN_Y__MIN  = GPIO_Pin_13, ///< Y-axis home / minimum travel switch
    PIN_Y__MAX  = GPIO_Pin_14  ///< Y-axis maximum travel switch

} PINS_t;


/* ============================================================
 *  STRUCTURES
 * ============================================================ */

/**
 * @brief   Runtime state of the drawing machine.
 *
 * Tracks position, pen state, and motion speed.
 * Updated by motion functions — do not write directly from ISR context.
 */
typedef struct state
{
    int16_t  posX;          ///< Current X position in steps from home (signed — allows negative jog)
    int16_t  posY;          ///< Current Y position in steps from home

    bool     penDown;       ///< True if pen is in contact with surface
    bool     enable;        ///< True if stepper drivers are energised (EN pin LOW)

    uint32_t stepDelay;     ///< Current step interval in microseconds — lower = faster

} state;

/**
 * @brief   Bundle of GPIO handles for all gantry pins.
 *
 * Initialised once during setup. Each field wraps a GPIO port + pin +
 * mode config and is passed to GPIO_init() and GPIO_WriteToOutputPin().
 *
 * @note    Typo preserved for now (pinDecleration) — rename to
 *          pinDeclaration in a future refactor pass.
 */
typedef struct pinDecleration
{
    /* --- X-axis stepper --- */
    GPIO_Handler_t X_DIR;           ///< Direction output
    GPIO_Handler_t X_STEP;          ///< Step pulse output
    GPIO_Handler_t X_EN;            ///< Driver enable output

    /* --- Y-axis stepper --- */
    GPIO_Handler_t Y_DIR;
    GPIO_Handler_t Y_STEP;
    GPIO_Handler_t Y_EN;

    /* --- Microstepping resolution --- */
    GPIO_Handler_t X_MICROSTEP0;    ///< MS1 for X driver
    GPIO_Handler_t X_MICROSTEP1;    ///< MS2 for X driver
    GPIO_Handler_t X_MICROSTEP2;    ///< MS3 for X driver

    GPIO_Handler_t Y_MICROSTEP0;    ///< MS1 for Y driver
    GPIO_Handler_t Y_MICROSTEP1;    ///< MS2 for Y driver
    GPIO_Handler_t Y_MICROSTEP2;    ///< MS3 for Y driver

    /* --- Servo --- */
    GPIO_Handler_t SERVO;           ///< AF output for TIM3 PWM (pen lift)

    /* --- Limit switches --- */
    GPIO_Handler_t X_MIN;           ///< X home switch (INPUT_PULLUP, active LOW)
    GPIO_Handler_t X_MAX;           ///< X max travel switch
    GPIO_Handler_t Y_MIN;           ///< Y home switch
    GPIO_Handler_t Y_MAX;           ///< Y max travel switch

} pinDecleration;


/* ============================================================
 *  SHARED INSTANCES
 *  Defined in plotter.c — extern here for use across modules.
 * ============================================================ */

extern pinDecleration GantryPins;  ///< Global GPIO handle bundle — initialised in plotter.c
extern state CurrentState;         ///< Global machine state — updated by stepper/servo drivers


/* ============================================================
 *  MODULE INCLUDES
 *  Included after type definitions so child headers can use
 *  state, pinDecleration, and PINS_t without forward declarations.
 * ============================================================ */

#include "servo.h"
#include "stepper.h"
#include "uart.h"
#include "timer.h"

#endif /* INC_PLOTTER_H_ */