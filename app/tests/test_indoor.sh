#!/bin/sh
# Indoor sensor (BME280) tests on the VM - no hardware needed.
# Run from app/:  make test-indoor
# Real sensor on the Pi:  make run-smartwindow

FAKE=/tmp/fake_iio/in_temp_input    # the fake sensor file
OUT=/tmp/fake_iio/output.txt        # what the program printed
RESULT=0                            # 0 = all passed, 1 = something failed
mkdir -p /tmp/fake_iio

# Run the program with config file $1, save what it prints.
# The program never stops by itself: stop it after 13 s, enough for
# 3 bad readings.
run() {
    timeout 13 stdbuf -oL ./build/smartwindow manual "$1" > $OUT 2>&1
}

# PASS if the program printed the text $1
check() {
    if grep -q "$1" $OUT; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        RESULT=1
    fi
}

echo "=== Indoor 1: SDA or SCL wire disconnected (FR-16, FR-18) ==="
echo 21500 > $FAKE
(sleep 5; : > $FAKE) &             # after 5 s: nothing to read
run tests/test.conf
check "every 2 s"
check "Indoor: 21.50 C"
check "No answer"
check "Indoor sensor FAILED after 3"

echo "=== Indoor 2: no config file, no sensor (FR-19) ==="
run /tmp/no_such_file.conf
check "every 5 s"
check "Cannot open /dev/i2c-1"
check "Indoor sensor FAILED after 3"

echo "=== Indoor 3: the sensor lost its power for a moment (FR-16) ==="
echo reset > $FAKE
run tests/test.conf
check "No measurement"
check "Indoor sensor FAILED after 3"

echo "=== Indoor 4: impossible temperature (FR-16) ==="
echo 99000 > $FAKE
run tests/test.conf
check "Out of range (99.00 C)"
check "Indoor sensor FAILED after 3"

echo
exit $RESULT