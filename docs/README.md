# Conveyor Belt Sorting Machine Firmware

This project contains firmware for an Arduino Nano/ATmega328P conveyor-belt
sorting machine. The firmware moves the belt continuously, detects objects
with a VL6180 time-of-flight sensor, classifies their color with an APDS9960
RGBC sensor, and actuates one of three servo diverters for supported items.

## System operation

The following describes one complete object-processing cycle using the current
firmware behavior.

### 1. Startup and idle operation

1. `main.c` initializes the timers, UART, I2C bus, stepper driver, servos,
	sensors, and the application modules.
2. The belt is started at the configured speed. The TB6600 driver generates
	the step pulses in the background.
3. The three servos are centered, the presence light is turned off, and the
	color-sensor illumination lights are turned on.
4. The main loop repeatedly calls the application modules while the belt is
	moving:
	- `sense_poll()` checks whether an object has been detected.
	- `decide_tick()` checks whether a previously accepted diversion is ready.
	- `actuate_tick()` returns diverters to center when their movement time has
	  ended.
5. While no object is detected, the system remains in this loop. The belt
	continues moving and periodic counters may be sent over UART.

### 2. Detecting an object

1. The VL6180 continuously performs range measurements and asserts its active-
	low GPIO1 interrupt when a measurement is below the configured low threshold
	(60 mm).
2. The `interrupts` app module records the external interrupt in a flag. The
	interrupt handler does not read the sensor or perform application logic.
3. On its next call, `sense_poll()` consumes the flag (and also checks whether
	the interrupt pin is still low, to recover from a missed edge). If no object
	is currently being measured, it starts a new detection session.
4. The sensing module records the detection start time and turns on the
	presence light. This is the beginning of the item's measurement period.

The relevant app module is `src/app/interrupts.c` and its public interface is
in `src/app/interrupts.h`. The application-level interpretation of the event
is handled by `src/app/sense.c`.

### 3. Measuring and classifying the object

1. While the detection session is active, `sense_poll()` continues consuming
	VL6180 low-threshold events.
2. It also collects color samples from the APDS9960 at the configured sample
	interval. These samples are averaged for the completed item.
3. When no new distance-sensor event has arrived for the configured quiet
	timeout, the session ends. The presence light is turned off. The recorded
	exit time is the timestamp of the last event, not a separately measured
	physical trailing edge.
4. The object length is estimated from:

	`(last event time - first event time) × belt speed`

5. The estimated length is classified as either `LEN_SMALL` or
	`LEN_NOT_SMALL`.
6. The averaged color values are classified as red, green, blue, or other.
	Very low light results are marked as ambiguous.
7. `sense_poll()` returns a completed `SenseResult` to `main.c`. Until a
	session finishes, it returns no completed result.

The `sense` app module performs detection-session tracking, length estimation,
color-sample collection, and classification. 

### 4. Choosing what happens to the object

1. `main.c` sends the completed color and length information to
	`decide_route()` in the `decide` app module.
2. A small red item is assigned to `POS1`, a small green item to `POS2`, and
	a small blue item to `POS3`.
3. A large item or a `COLOR_OTHER` item is treated as pass-through and is not
	sent to a diverter. An ambiguous color result is recorded as a fault and
	stops processing for that item before a route is selected.
4. For a routed item, `decide_schedule()` calculates a due time from the
	result's last-event timestamp, the belt speed, and the configured distance
	to that diverter. `ACTUATION_ADVANCE_MS` may move the due time earlier, but
	never before the timestamp supplied to the scheduler.
5. The request can be refused if the scheduler is full, the throughput limit
	has been reached, or the routing information is invalid.

The `decide` app module is responsible for the classification-to-position
decision and for keeping accepted future diversions. It does not move a servo
when `decide_schedule()` is called; it only records a future action.

### 5. Moving the diverter

1. During later main-loop iterations, `decide_tick()` looks for an accepted
	diversion whose planned time has arrived.
2. If the minimum spacing since the previous diversion has passed,
	`decide_tick()` calls `actuate_fire()` for the selected position.
3. The `actuate` app module moves the corresponding servo to its deflection
	position.
4. After the configured servo dwell time, a later call to `actuate_tick()`
	returns that servo to center.
5. The item counters are updated in `main.c`: total detected, diverted,
	passed through, fault, and per-color counters.

The `actuate` app module controls diverter positions and process counters.
The `interrupts`, `sense`, `decide`, and `actuate` modules therefore form the
application-level processing chain:

`interrupts -> sense -> decide -> actuate`

After these steps, the main loop returns to idle operation and waits for the
next object.

## Module layout

- `src/main.c`: firmware entry point and main control loop.
- `src/app/`: application behavior: sensing, routing, actuation, and interrupt coordination.
- `src/drivers/`: device drivers for the VL6180, APDS9960, TB6600, and servos.
- `src/hal/`: ATmega328P GPIO, timer, UART, and TWI/I2C interfaces.
- `src/platform/`: board pin assignments and compile-time mechanical/timing configuration.
- `src/utils/`: serial logging helpers.

## Hardware

- Arduino Nano-compatible ATmega328P running at 16 MHz.
- VL6180 at I2C address `0x29`; APDS9960 at I2C address `0x39`.
- UART at 115200 baud, 8 data bits, no parity, 1 stop bit.
- VL6180 GPIO1 connected to D2/INT0 and configured as an active-low signal.
- TB6600 STEP/DIR/EN connected to D9/D8/D7.
- Servo outputs connected to D5, D6, and D10.
- Color illumination LEDs connected to D3 and D4.
- Onboard LED D13 used as the object-presence indicator. (To be changed to separate LED)

The pin mapping and mechanical constants are defined in
`src/platform/pins.h` and `src/platform/config.h`. The pin assignments are
compile-time values; changing pins used by the timer ISRs also requires
updating the corresponding fast-path code and its compile-time checks.

## Build

The repository currently contains build scripts for macOS/Linux and Windows:

```sh
scripts/build.sh
```

```powershell
scripts/build.ps1
```

The AVR toolchain and `avrdude` must be installed and available through the
script's tool search paths. The build scripts do not flash the device;
`avrdude` must be invoked separately with the generated
`build/firmware.hex`. Build outputs are written to `build/`.


