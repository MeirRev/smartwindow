#!/bin/sh
# Indoor sensor (BME280) tests on the VM - no hardware needed.
# Run from app/:  make test-indoor
# Real sensor on the Pi:  make run-indoor

FAKE=/tmp/fake_iio/in_temp_input
mkdir -p /tmp/fake_iio

echo "=== Indoor 1: config file overrides defaults (FR-18) + failure count (FR-16) ==="
echo "Expect: 'every 2 s', 21.50 C, then 1/3, 2/3, FAILED after 3"
echo 21500 > $FAKE
(sleep 5; echo abc > $FAKE) &      # break the sensor after 5 seconds
./build/indoor_temp tests/test.conf

echo
echo "=== Indoor 2: no config file -> defaults from config.h (FR-19) ==="
echo "Expect: 'every 5 s' and the iio path, then FAILED after 3 (no real sensor on VM)"
./build/indoor_temp /tmp/no_such_file.conf

echo