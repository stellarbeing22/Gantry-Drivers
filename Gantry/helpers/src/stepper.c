/* ============================================================
 * @file        stepper.c
 * @brief       Stepper motor driver implementation for X/Y gantry
 * @author      Harpreet Singh
 * @date        2026-05-05
 *
 * @details
 *   Drives two DRV8825 stepper drivers via GPIO bit-banging.
 *   Provides two distinct motion modes:
 *
 *   moveto()    — sequential: moves X to completion, then Y.
 *                 Produces an L-shaped path. Use for rapid positioning
 *                 (pen up) where path shape does not matter.
 *
 *   bresenham() — simultaneous: steps both axes together using
 *                 Bresenham interpolation. Produces a straight line.
 *                 Use for all drawing moves (pen down).
 *
 *   Step pulse timing (per axis, per step):
 *     SET → delay_us(stepDelay) → RESET → delay_us(stepDelay)
 *     Total period per step = 2 × stepDelay µs
 *     e.g. stepDelay = 700 µs → ~714 steps/sec per axis
 * ============================================================ */

#include "plotter.h"


/* ============================================================
 *  PRIVATE CONSTANTS
 * ============================================================ */

/* Array indices for X_Pins[] / Y_Pins[] in initGPIO().
 * These are tied to the array ordering — if the order changes, update these. */
#define PIN_ARRAY_MAX_IDX   2   ///< Index of X_MAX / Y_MAX in the pin arrays
#define PIN_ARRAY_MIN_IDX   3   ///< Index of X_MIN / Y_MIN in the pin arrays
#define PIN_ARRAY_LEN       8   ///< Total pins per axis in initGPIO()


/* ============================================================
 *  INITIALISATION
 * ============================================================ */

void initGPIO(void)
{
    /* Arrays of pointers into GantryPins — lets us init all pins in a loop
     * instead of 16 individual GPIO_init() calls.
     * Order must match the X[] / Y[] pin number arrays below. */

    GPIO_Handler_t *X_Pins[PIN_ARRAY_LEN] = {
        &GantryPins.X_DIR,
        &GantryPins.X_STEP,
        &GantryPins.X_MAX,      // index PIN_ARRAY_MAX_IDX = 2
        &GantryPins.X_MIN,      // index PIN_ARRAY_MIN_IDX = 3
        &GantryPins.X_EN,
        &GantryPins.X_MICROSTEP0,
        &GantryPins.X_MICROSTEP1,
        &GantryPins.X_MICROSTEP2
    };

    GPIO_Handler_t *Y_Pins[PIN_ARRAY_LEN] = {
        &GantryPins.Y_DIR,
        &GantryPins.Y_STEP,
        &GantryPins.Y_MAX,      // index PIN_ARRAY_MAX_IDX = 2
        &GantryPins.Y_MIN,      // index PIN_ARRAY_MIN_IDX = 3
        &GantryPins.Y_EN,
        &GantryPins.Y_MICROSTEP0,
        &GantryPins.Y_MICROSTEP1,
        &GantryPins.Y_MICROSTEP2
    };

    /* Pin numbers in the same order as the handler arrays above */
    PINS_t X[PIN_ARRAY_LEN] = {
        PIN_X_DIR, PIN_X_STEP, PIN_X__MAX, PIN_X__MIN,
        PIN_X_EN, X_micro0, X_micro1, X_micro2
    };

    PINS_t Y[PIN_ARRAY_LEN] = {
        PIN_Y_DIR, PIN_Y_STEP, PIN_Y__MAX, PIN_Y__MIN,
        PIN_Y_EN, Y_micro0, Y_micro1, Y_micro2
    };

    /* --- Servo pin (GPIOA, AF push-pull for TIM3 CH1) --- */
    GPIO_Handler_t *servo_pin = &GantryPins.SERVO;
    servo_pin->pGPIOx                         = GPIOA;
    servo_pin->GPIO_PinConfig.GPIO_PinNumber  = PIN_SERVO;
    servo_pin->GPIO_PinConfig.GPIO_PinMode    = SERVO_MODE;
    GPIO_init(servo_pin);

    /* --- X-axis pins --- */
    for (int i = 0; i < PIN_ARRAY_LEN; i++)
    {
        X_Pins[i]->pGPIOx                        = STEPPER_X_PORT;
        X_Pins[i]->GPIO_PinConfig.GPIO_PinNumber  = X[i];

        if (i == PIN_ARRAY_MIN_IDX || i == PIN_ARRAY_MAX_IDX)
        {
            /* Limit switches: input with pull-up (active LOW — switch pulls to GND) */
            X_Pins[i]->GPIO_PinConfig.GPIO_PinMode = STEPPER_LIM_MODE;
            X_Pins[i]->GPIO_PinConfig.GPIO_PU_PD   = GPIO_PULLUP;
        }
        else
        {
            X_Pins[i]->GPIO_PinConfig.GPIO_PinMode = STEPPER_PIN_MODE;
        }

        GPIO_init(X_Pins[i]);
    }

    /* --- Y-axis pins (same pattern, different port) --- */
    for (int i = 0; i < PIN_ARRAY_LEN; i++)
    {
        Y_Pins[i]->pGPIOx                        = STEPPER_Y_PORT;
        Y_Pins[i]->GPIO_PinConfig.GPIO_PinNumber  = Y[i];

        if (i == PIN_ARRAY_MIN_IDX || i == PIN_ARRAY_MAX_IDX)
        {
            Y_Pins[i]->GPIO_PinConfig.GPIO_PinMode = STEPPER_LIM_MODE;
            Y_Pins[i]->GPIO_PinConfig.GPIO_PU_PD   = GPIO_PULLUP;
        }
        else
        {
            Y_Pins[i]->GPIO_PinConfig.GPIO_PinMode = STEPPER_PIN_MODE;
        }

        GPIO_init(Y_Pins[i]);
    }
}


void enableStepper(void)
{
    if (CurrentState.enable) return;    // idempotent — safe to call multiple times

    GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_EN, GPIO_PIN_RESET);   // EN active LOW
    GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_EN, GPIO_PIN_RESET);
    CurrentState.enable = true;

    delay_ms(5);    // DRV8825 driver wake-up time before accepting step pulses (datasheet §7.4)
}


void disableStepper(void)
{
    if (!CurrentState.enable) return;   // idempotent

    GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_EN, GPIO_PIN_SET);     // EN HIGH = disabled
    GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_EN, GPIO_PIN_SET);
    CurrentState.enable = false;

    delay_ms(5);    // allow drivers to settle before next enable cycle
}


/* ============================================================
 *  LIMIT SWITCHES
 * ============================================================ */

/* All four functions follow the same pattern:
 * GPIO_ReadFromInputPin returns 1 when pin is HIGH (switch open, pull-up active).
 * Switch triggers → pin pulled LOW → read returns 0 → we invert → return true. */

bool x_min(void) { return !GPIO_ReadFromInputPin(STEPPER_X_PORT, PIN_X__MIN); }
bool x_max(void) { return !GPIO_ReadFromInputPin(STEPPER_X_PORT, PIN_X__MAX); }
bool y_min(void) { return !GPIO_ReadFromInputPin(STEPPER_Y_PORT, PIN_Y__MIN); }
bool y_max(void) { return !GPIO_ReadFromInputPin(STEPPER_Y_PORT, PIN_Y__MAX); }


/* ============================================================
 *  SINGLE-AXIS PRIMITIVES
 * ============================================================ */

void moveX(uint16_t steps, bool dir)
{
    GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_DIR, dir);

    for (int i = 0; i < steps; i++)
    {
        if (stopFlag)                          break;  // emergency stop
        if (dir == DIRECTION_POS && x_max())   break;  // software + hardware travel limit
        if (dir == DIRECTION_NEG && x_min())   break;

        /* Step pulse: SET → hold → RESET → hold
         * Full period = 2 × stepDelay µs. DRV8825 min step pulse = 1.9 µs (datasheet §6.6),
         * so any stepDelay ≥ 2 µs satisfies the requirement. */
        GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_STEP, GPIO_PIN_SET);
        delay_us(CurrentState.stepDelay);
        GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_STEP, GPIO_PIN_RESET);
        delay_us(CurrentState.stepDelay);

        (dir == DIRECTION_POS) ? CurrentState.posX++ : CurrentState.posX--;
    }
}


void moveY(uint16_t steps, bool dir)
{
    GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_DIR, dir);

    for (int i = 0; i < steps; i++)
    {
        if (stopFlag)                          break;
        if (dir == DIRECTION_POS && y_max())   break;
        if (dir == DIRECTION_NEG && y_min())   break;

        GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_STEP, GPIO_PIN_SET);
        delay_us(CurrentState.stepDelay);
        GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_STEP, GPIO_PIN_RESET);
        delay_us(CurrentState.stepDelay);

        (dir == DIRECTION_POS) ? CurrentState.posY++ : CurrentState.posY--;
    }
}


void setSpeed(uint16_t speed)
{
    /* Clamp to safe range:
     * < 500 µs → missed steps likely at full step; increase if using microstepping.
     * > 1800 µs → unreasonably slow; not enforced but rejected to catch bad UART input. */
    if (speed < 500 || speed > 1800) return;    // TODO: consider returning a Status_t error instead of silent no-op

    CurrentState.stepDelay = speed;
}


/* ============================================================
 *  COORDINATED MOTION
 * ============================================================ */

bool moveto(int16_t x, int16_t y)
{
    if (x < 0 || x > X_MAX_STEPS) return false;    // software bed boundary check
    if (y < 0 || y > Y_MAX_STEPS) return false;

    int16_t dx = x - CurrentState.posX;
    int16_t dy = y - CurrentState.posY;

    bool dirX = (dx > 0) ? DIRECTION_POS : DIRECTION_NEG;
    bool dirY = (dy > 0) ? DIRECTION_POS : DIRECTION_NEG;

    /* NOTE: axes move sequentially (X completes, then Y).
     * Path is L-shaped, not straight. This is intentional for rapid
     * moves (pen up). For straight-line drawing use bresenham(). */
    moveX(abs(dx), dirX);
    moveY(abs(dy), dirY);

    return true;
}


bool jogto(int16_t dx, int16_t dy)
{
    /* Bounds check happens inside moveto() — no need to repeat here */
    return moveto(CurrentState.posX + dx, CurrentState.posY + dy);
}


bool bresenham(int16_t x, int16_t y)
{
    /* Clamp to bed limits — unlike moveto(), bresenham draws to the clamped
     * position rather than rejecting out-of-bounds targets */
    if (x < 0)           x = 0;
    if (x > X_MAX_STEPS) x = X_MAX_STEPS;
    if (y < 0)           y = 0;
    if (y > Y_MAX_STEPS) y = Y_MAX_STEPS;

    int16_t x1 = CurrentState.posX;
    int16_t y1 = CurrentState.posY;

    int16_t dx = abs(x - x1);
    int16_t dy = abs(y - y1);

    bool dirx = (x > x1) ? DIRECTION_POS : DIRECTION_NEG;
    bool diry = (y > y1) ? DIRECTION_POS : DIRECTION_NEG;

    /* Set direction pins once before the loop — direction must be stable
     * ≥ 650 ns before the first step pulse (DRV8825 datasheet §6.6) */
    GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_DIR, dirx);
    GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_DIR, diry);

    int32_t err      = dx - dy;     // Bresenham error accumulator
    int32_t maxSteps = dx + dy + 2; // upper bound on iterations — prevents infinite loop
                                    // on floating point drift (not applicable here, but safe guard)

    for (int32_t s = 0; s <= maxSteps; s++)
    {
        if (stopFlag)          return false;
        if (x1 == x && y1 == y) break;     // target reached — normal exit

        int32_t e2  = 2 * err;
        bool    doX = (e2 > -dy);   // Bresenham: step X if error favors it
        bool    doY = (e2 <  dx);   // Bresenham: step Y if error favors it

        /* Check limits only on the axis about to step — avoids false abort
         * when the other axis is already at its limit but not moving */
        if (doX)
        {
            if (dirx == DIRECTION_POS && x_max()) return false;
            if (dirx == DIRECTION_NEG && x_min()) return false;
        }
        if (doY)
        {
            if (diry == DIRECTION_POS && y_max()) return false;
            if (diry == DIRECTION_NEG && y_min()) return false;
        }

        /* Update error accumulator before stepping */
        if (doX) err -= dy;
        if (doY) err += dx;

        /* Pulse both step pins simultaneously — both SET before either RESET
         * ensures the axes step in sync within the same delay window */
        if (doX) GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_STEP, GPIO_PIN_SET);
        if (doY) GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_STEP, GPIO_PIN_SET);

        delay_us(CurrentState.stepDelay);

        GPIO_WriteToOutputPin(STEPPER_X_PORT, PIN_X_STEP, GPIO_PIN_RESET);
        GPIO_WriteToOutputPin(STEPPER_Y_PORT, PIN_Y_STEP, GPIO_PIN_RESET);

        delay_us(CurrentState.stepDelay);

       /* Update position per step so CurrentState reflects the last physically
 		* reached position on both normal completion and mid-move abort. */

		if (doX) { x1 += (dirx == DIRECTION_POS) ? 1 : -1; CurrentState.posX = x1; }
		if (doY) { y1 += (diry == DIRECTION_POS) ? 1 : -1; CurrentState.posY = y1; }
    }
    return true;
}


/* ============================================================
 *  HOMING
 * ============================================================ */

bool home(void)
{
    uint32_t savedDelay = CurrentState.stepDelay;
    CurrentState.stepDelay = GO_HOME_SPEED;     // slow down for reliable switch detection

    /* --- Home X axis --- */
    while (!x_min())
    {
        if (stopFlag)  { CurrentState.stepDelay = savedDelay; return false; }
        if (x_max())   { CurrentState.stepDelay = savedDelay; return false; }  // wrong end — hardware error
        moveX(1, DIRECTION_NEG);
    }

    /* --- Home Y axis --- */
    while (!y_min())
    {
        if (stopFlag)  { CurrentState.stepDelay = savedDelay; return false; }
        if (y_max())   { CurrentState.stepDelay = savedDelay; return false; }
        moveY(1, DIRECTION_NEG);
    }

    /* Back off HOME_COORDS steps so machine doesn't rest on the switches */
    moveX(HOME_COORDS, DIRECTION_POS);
    moveY(HOME_COORDS, DIRECTION_POS);

    /* Zero coordinate reference — all subsequent moves are relative to this point */
    CurrentState.posX = 0;
    CurrentState.posY = 0;

    CurrentState.stepDelay = savedDelay;        // restore speed set before homing

    return true;
}