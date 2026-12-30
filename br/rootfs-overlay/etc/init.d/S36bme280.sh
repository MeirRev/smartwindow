#!/bin/sh
# Connect the BME280 to its driver (bmp280, built into the kernel).
# The driver looks for the sensor only once, at boot. If the sensor did
# not answer then, this asks the driver to try again.

DRIVER=/sys/bus/i2c/drivers/bmp280
SENSOR=1-0076

case "$1" in
    start)
        printf "Connecting BME280: "
        # Already connected at boot: nothing to do
        [ -e $DRIVER/$SENSOR ] || echo $SENSOR > $DRIVER/bind
        [ -e $DRIVER/$SENSOR ] && echo "OK" || echo "FAIL (check the wires)"
        ;;
esac