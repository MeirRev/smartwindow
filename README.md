# Smart Window

A window that opens and closes by itself, by temperature and rain.
Final project in Embedded Linux: Raspberry Pi 5, Buildroot, C.

## What it does

| Mode | When the window moves |
|---|---|
| Winter | Opens at 19 C outside or more, closes at 17 C or less |
| Summer | Opens when outside is 2 C cooler than inside, closes when it is 2 C warmer |
| Manual | Only by the Open/Close button |

- Rain closes the window when "close on rain" is on.
- After a restart it continues in the same mode, with the window in the same position.
- If a temperature sensor fails 3 times in a row, it goes to manual mode and the red LED turns on.

## Folders

| Folder | What is inside |
|---|---|
| [`app/`](app) | The program and its Makefile |
| [`br/`](br) | The Buildroot configuration and the patch |

## Wiring

**Pin** is the place on the 40-pin header, where the wire goes.
**GPIO** is the number of the same pin in the code.

### Sensors and motor

| Part | Signal | Pin | GPIO |
|---|---|---|---|
| Outdoor temperature, DS18B20 | 1-Wire data | 7 | 4 |
| Indoor temperature, BME280 (address 0x76) | I2C SDA | 3 | 2 |
| | I2C SCL | 5 | 3 |
| Rain sensor | Digital input | 11 | 17 |
| Servo motor, MG90S | PWM | 12 | 18 |

The servo gets its power from a separate 5V supply.

### Buttons

| Button | Pin | GPIO |
|---|---|---|
| Open/Close | 32 | 12 |
| Summer | 36 | 16 |
| Winter | 38 | 20 |
| Close on rain | 40 | 21 |

The buttons use the internal pull-up.

### LEDs

| LED | Pin | GPIO |
|---|---|---|
| Sensor fault (red) | 29 | 5 |
| Open/Close | 31 | 6 |
| Close on rain | 33 | 13 |
| Summer | 35 | 19 |
| Winter | 37 | 26 |

Every LED has a 220 ohm resistor.

## How the software works

At boot, two processes start:

    +------------------+        +------------------+        +------------------+
    | S99smartwindow   | starts |  Guard process   | starts | Service process  |
    | (start script)   |------->|  (watches only)  |------->| (does the work)  |
    +------------------+        +------------------+        +------------------+
                                         ^                           |
                                         |   if it crashes: start    |
                                         +---- it again after 1 s ---+

Inside the service process:

    Indoor temperature thread  ---+
                                  |
    Outdoor temperature thread ---+     +-------------+     +------------+     +--> Motor thread --> window
                                  +---->| Event queue |---->| Controller |-----+
    Rain thread                ---+     +-------------+     +------------+     +--> LEDs
                                  |
    Buttons thread             ---+

1. Each thread puts events in the queue: a new temperature, "rain confirmed", "button pressed".
2. The controller (the main thread) takes one event at a time and decides: open, close, or stay.
3. The motor thread moves the window, and the LEDs show the current state.
4. The controller saves the mode and the window position, for the next start.

## Known limits

- A thread that is stuck, without a crash, is not detected.
- A disconnected rain sensor reads as dry, and a disconnected servo is not detected.
- The outdoor sensor is read about every 5.75 s: 5 s of sleep and 0.75 s of reading.
