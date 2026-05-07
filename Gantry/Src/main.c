
// ============================================================
//  DRAWING MACHINE FIRMWARE
//  ESP32 + 2x NEMA17 + Servo pen lift
//  Author: generated for Harry's repurposed gantry
// ============================================================
//
//  CUSTOM COMMAND SET
//  ------------------
//  HELLO                       → HELLO_PLOTTER  (handshake)
//  STATUS                      → X:<n> Y:<n> PEN:<UP|DOWN> LIM:<xmin xmax ymin ymax>
//  HOME                        → homes both axes, replies ACK
//  STOP                        → emergency stop, replies STOPPED
//  RESUME                      → clears stop flag, replies ACK
//
//  PEN UP                      → lift pen, replies ACK
//  PEN DOWN                    → lower pen, replies ACK
//
//  MOVE X<n> Y<n>              → absolute move (no drawing), replies ACK / FAIL
//  MOVE X<n>                   → move X only
//  MOVE Y<n>                   → move Y only
//
//  JOG X<n> Y<n>               → relative move, replies ACK / FAIL
//  JOG X<n>
//  JOG Y<n>
//
//  DRAW X<n> Y<n>              → pen down, linear move to abs pos, pen up, replies ACK / FAIL
//
//  LINE X<n> Y<n>              → Bresenham line from current pos to X,Y (pen stays as-is)
//                                useful for chained drawing without pen lifting
//
//  SPEED <n>                   → set step delay in microseconds (default 700), replies ACK
//
//  G-CODE PASSTHROUGH
//  ------------------
//  G0 X<n> Y<n>                → rapid move (pen up)
//  G1 X<n> Y<n>                → linear draw (pen down)
//  G28                         → home all axes
//  M3 / M4                     → pen down
//  M5                          → pen up
//  M0 / M2 / M30               → stop
//
//  NOTES
//  -----
//  - All coordinates are in STEPS (raw)
//  - Limit switches are INPUT_PULLUP → LOW = triggered
//  - Serial: 115200 baud, newline terminated
//  - Queue holds up to 100 commands
//  - On startup: homes, prints READY
// ============================================================

#include "plotter.h"

volatile bool stopFlag = false;

int main()
{
	delay_init();

	GPIO_Handler_t TimerDemo;
	TimerDemo.pGPIOx = GPIOA;
	TimerDemo.GPIO_PinConfig.GPIO_PinNumber = GPIO_Pin_0;
	TimerDemo.GPIO_PinConfig.GPIO_PinMode = GPIO_OUT_PP_2;

	GPIO_init(&TimerDemo);
	while(1)
	{
		GPIO_WriteToOutputPin(GPIOA, GPIO_Pin_0, GPIO_PIN_SET);
		delay_ms(800);
		GPIO_WriteToOutputPin(GPIOA, GPIO_Pin_0, GPIO_PIN_RESET);
		delay_ms(800);
	}

}

