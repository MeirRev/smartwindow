#!/bin/sh
# Outdoor sensor (DS18B20) tests on the VM - no hardware needed.
# Run from app/:  make test-outdoor
# Real sensor on the Pi:  make run-outdoor

FAKE=/tmp/fake_w1/temperature
mkdir -p /tmp/fake_w1

echo "=== Outdoor 1: config file overrides defaults (FR-18) + failure count (FR-16) ==="
echo "Expect: 'every 2 s', 15.12 C, then 1/3, 2/3, FAILED after 3"
echo 15125 > $FAKE
(sleep 5; echo abc > $FAKE) &      # break the sensor after 5 seconds
./build/outdoor_temp tests/test.conf

echo
echo "=== Outdoor 2: no config file -> defaults from config.h (FR-19) ==="
echo "Expect: 'every 5 s' and the w1 path, then FAILED after 3 (no real sensor on VM)"
./build/outdoor_temp /tmp/no_such_file.conf

echo
echo "=== Outdoor 3: 85000 = power-on value, not a real reading (FR-16) ==="
echo "Expect: 'out of range: 85.00' 3 times, then FAILED after 3"
echo 85000 > $FAKE
./build/outdoor_temp tests/test.conf

echo