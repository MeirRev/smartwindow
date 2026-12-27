#!/bin/sh
# Outdoor sensor (DS18B20) tests on the VM - no hardware needed.
# Run from app/:  make test-outdoor
# Real sensor on the Pi:  make run-smartwindow

FAKE=/tmp/fake_w1/w1_slave      # the fake sensor file
OUT=/tmp/fake_w1/output.txt     # what the program printed
RESULT=0                        # 0 = all passed, 1 = something failed
mkdir -p /tmp/fake_w1

# Write a fake w1_slave file. $1 = the 9 bytes, $2 = temperature in 1/1000 C
fake() {
    printf '%s : crc=ok YES\n%s t=%s\n' "$1" "$1" "$2" > $FAKE
}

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

echo "=== Outdoor 1: data wire disconnected (FR-16, FR-18) ==="
fake "00 01 7f 80 7f ff 10 10 db" 16000
(sleep 5; : > $FAKE) &                             # after 5 s: empty file
run tests/test.conf
check "every 2 s"
check "Outdoor: 16.00 C"
check "No answer"
check "Outdoor sensor FAILED after 3"

echo "=== Outdoor 2: no config file, no sensor (FR-19) ==="
run /tmp/no_such_file.conf
check "every 5 s"
check "Sensor not found: check its ID"
check "Outdoor sensor FAILED after 3"

echo "=== Outdoor 3: a real 0 C is accepted, all zeros (no power) is not ==="
fake "00 00 7f 80 7f ff 10 10 e6" 0
(sleep 5; fake "00 00 00 00 00 00 00 00 00" 0) &   # after 5 s: 3.3V wire out
run tests/test.conf
check "Outdoor: 0.00 C"
check "Settings byte is 00"
check "Outdoor sensor FAILED after 3"

echo "=== Outdoor 4: 85 C is the power-on value, not a reading (datasheet p.5) ==="
fake "50 05 7f 80 7f ff 0c 10 93" 85000
run tests/test.conf
check "Out of range (85.00 C)"
check "Outdoor sensor FAILED after 3"

echo
exit $RESULT