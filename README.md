# Gantry Drivers
STM32F103RB firmware for a 2-axis pen plotter — bare-metal, no HAL.

Drives two NEMA17 steppers via DRV8825 and a servo pen lift over a UART command interface. Accepts both a custom command set and G-code passthrough.

---

## Hardware

| Component | Details |
|---|---|
| MCU | STM32F103RB (Cortex-M3, 8 MHz HSI) |
| Stepper drivers | 2× DRV8825 |
| Motors | 2× NEMA17 |
| Pen lift | SG90 / MG90S servo on TIM3 CH1 (PA6) |
| Limit switches | 4× mechanical, INPUT\_PULLUP (active LOW) |
| Interface | UART 115200 baud, newline terminated |

**Pin map** (provisional — verify against schematic before bring-up):

| Signal | Port | Pin |
|---|---|---|
| X DIR / STEP / EN | GPIOA | 0 / 1 / 2 |
| Y DIR / STEP / EN | GPIOB | 0 / 1 / 2 |
| X / Y MS0–MS2 | GPIOA / GPIOB | 3 / 4 / 5 |
| Servo PWM (TIM3 CH1) | GPIOA | 10 |
| X MIN / MAX | GPIOA | 11 / 12 |
| Y MIN / MAX | GPIOA | 13 / 14 |

---

## Project Structure

```
Gantry/
├── drivers/            # STM32F103 peripheral drivers (GPIO, RCC, ...)
├── helpers/
│   ├── inc/            # Module headers
│   │   ├── plotter.h   # Top-level include — shared types, pin map, extern state
│   │   ├── servo.h     # Servo API
│   │   ├── stepper.h   # Stepper / motion API
│   │   └── uart.h      # UART command parser API
│   ├── src/            # Module implementations
│   │   ├── servo.c
│   │   ├── stepper.c
│   │   └── uart.c
│   └── utils/
│       ├── timer.h     # TIM2 delay + TIM3 PWM register map
│       └── timer.c
└── Src/
    └── main.c
```

Include `plotter.h` only — it pulls in all child headers in the correct order.

---

## Firmware Overview

### Timers

| Timer | Function | Config |
|---|---|---|
| TIM2 | Blocking delay (1 µs resolution) | PSC = 7 → 1 MHz tick, ARR = 0xFFFF |
| TIM3 CH1 | Servo PWM (PA6) | PSC = 7 → 1 MHz tick, ARR = 20000 → 50 Hz |

> **Clock note:** running on HSI at 8 MHz (no PLL). `delay_us()` has ~10 µs overhead at this speed — do not use for sub-20 µs timing. Update `SYSCLK` in `timer.h` if you enable the PLL.

### Motion

Two motion modes are available:

- `moveto(x, y)` — moves X to completion, then Y (L-shaped path). Use for rapid moves with pen up.
- `bresenham(x, y)` — steps both axes simultaneously for a straight-line path. Used internally for all drawing moves.

All moves check `stopFlag` and limit switches on every step. Position is tracked in `CurrentState.posX / posY` (steps from home). Must call `home()` before any coordinated move.

### Startup Sequence

```
delay_init() → pwm_init() → initGPIO() → enableStepper() → home() → [ready]
```

On UART connect, send `HELLO` — firmware replies `HELLO_PLOTTER`.

---

## Command Set

### Motion

| Command | Description |
|---|---|
| `HOME` | Home both axes, reply `ACK` |
| `MOVE X<n> Y<n>` | Absolute move, pen up (L-path) |
| `MOVE X<n>` / `MOVE Y<n>` | Single-axis absolute move |
| `JOG X<n> Y<n>` | Relative move from current position |
| `DRAW X<n> Y<n>` | Pen down → Bresenham move → pen up |
| `LINE X<n> Y<n>` | Bresenham move, pen state unchanged (chain drawing) |
| `SPEED <n>` | Set step delay in µs (range: 500–1800, default 700) |

### Pen

| Command | Description |
|---|---|
| `PEN UP` | Lift pen, reply `ACK` |
| `PEN DOWN` | Lower pen, reply `ACK` |

### System

| Command | Reply |
|---|---|
| `HELLO` | `HELLO_PLOTTER` |
| `STATUS` | `X:<n> Y:<n> PEN:<UP\|DOWN> LIM:<xmin xmax ymin ymax>` |
| `STOP` | `STOPPED` — sets emergency stop flag |
| `RESUME` | `ACK` — clears stop flag |

### G-code Passthrough

| G-code | Action |
|---|---|
| `G0 X<n> Y<n>` | Rapid move (pen up) |
| `G1 X<n> Y<n>` | Linear draw (pen down) |
| `G28` | Home all axes |
| `M3` / `M4` | Pen down |
| `M5` | Pen up |
| `M0` / `M2` / `M30` | Stop |

All coordinates are in **raw steps** from home. Queue depth: 100 commands.

---

## Building

Tested in STM32CubeIDE / VS Code with the STM32 extension (Launchpad).

1. Clone the repo and open as a STM32 project.
2. Verify pin assignments in `plotter.h` against your schematic.
3. Confirm `SYSCLK` in `timer.h` matches your clock tree.
4. Build and flash via ST-Link.

---

## Known Limitations

- `delay_us()` has ~10 µs overhead at 8 MHz HSI. Enable PLL for tighter timing.
- Coordinates are `int16_t` — max travel is ±32767 steps per axis.
- After an emergency stop (`stopFlag`), position tracking may be inaccurate. Re-home before resuming.
- Pin assignments in `PINS_t` are provisional — confirm against schematic before hardware bring-up.

---

## Author

Harpreet Singh — [github.com/stellarbeing22](https://github.com/stellarbeing22)
