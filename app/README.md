# The program

## Files

| File | What it does |
|---|---|
| `src/main.c` | The guard, and the service: starts the threads and runs the controller |
| `src/controller.c` | All the decisions: modes, rain, buttons, sensor failure |
| `src/queue.c` | The event queue between the threads |
| `src/indoor_temp.c` | BME280, read directly over I2C, temperature only |
| `src/outdoor_temp.c` | DS18B20, through the w1 kernel driver |
| `src/rain.c` | Rain sensor: wet for 5 s = rain, dry for a while = stopped |
| `src/buttons.c` | Four buttons, with a 20 ms debounce |
| `src/motor.c` | Servo, through the sysfs PWM, one degree at a time |
| `src/leds.c` | The five LEDs |
| `src/state.c` | Saves the mode and the window position, and reads them at startup |
| `src/config.c` | Reads `/etc/smartwindow.conf` |

## Build for the board and install

The cross compiler comes from the Buildroot output folder. Its path is `CROSS_CC` in the
Makefile, and the address of the board is `PI`:

    make install-smartwindow PI=root@<board address>

This copies the program to `/usr/bin/smartwindow`, the settings to `/etc/smartwindow.conf`
and the start script to `/etc/init.d/S99smartwindow`, and starts it.

    make run-smartwindow MODE=winter

runs it in the terminal instead, to see the output. Ctrl+C stops it.

## On the board

    /etc/init.d/S99smartwindow stop
    /etc/init.d/S99smartwindow start
    grep smartwindow /var/log/messages
