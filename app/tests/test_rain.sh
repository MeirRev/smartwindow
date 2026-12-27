#!/bin/sh
# Rain sensor tests on the VM - no hardware needed.
# Run from app/:  make test-rain
# Real sensor on the Pi:  make run-smartwindow
# Times in tests/test.conf: rain after 2 s, stopped after 4 s

PIN=/tmp/fake_rain/pin              # the fake pin (a pipe)
OUT=/tmp/fake_rain/output.txt       # what the program printed
RESULT=0                            # 0 = all passed, 1 = something failed
mkdir -p /tmp/fake_rain
rm -f $PIN
mkfifo $PIN
exec 3<> $PIN                       # keep the pipe open during the tests

wet() { printf 0 >&3; }             # like the real sensor: wet = 0
dry() { printf 1 >&3; }             #                       dry = 1

# Start the program with config file $1. It never stops by itself.
# stdbuf -oL: write every line to the file at once.
start() {
    stdbuf -oL ./build/smartwindow manual "$1" > $OUT 2>&1 &
    PID=$!
    sleep 0.5
}
stop() {
    kill $PID
    wait $PID 2> /dev/null
}

# PASS if the program printed the text $1
check() {
    if grep -q -e "$1" $OUT; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        RESULT=1
    fi
}

# PASS if the program did NOT print the text $1
check_not() {
    if grep -q -e "$1" $OUT; then
        echo "FAIL: should not print $1"
        RESULT=1
    else
        echo "PASS: no $1"
    fi
}

echo "=== Rain 1: wet for less than the confirm time (FR-07) ==="
dry; start tests/test.conf
wet; sleep 1; dry; sleep 2
check "Sensor is DRY"
check "MAYBE_RAIN -> DRY"
check_not "EV_RAIN_CONFIRMED"
stop

echo "=== Rain 2: wet twice, but not in a row (FR-07) ==="
dry; start tests/test.conf
wet; sleep 1.5; dry; sleep 0.2; wet; sleep 1.5
check_not "EV_RAIN_CONFIRMED"
stop

echo "=== Rain 3: wet long enough (FR-07) ==="
dry; start tests/test.conf
wet; sleep 2.5
check "EV_RAIN_CONFIRMED"

echo "=== Rain 4: dry for less than the stop time (FR-08) ==="
dry; sleep 3; wet; sleep 2
check "MAYBE_STOPPED -> RAIN"
check_not "EV_RAIN_STOPPED"

echo "=== Rain 5: dry long enough (FR-08) ==="
dry; sleep 4.5
check "EV_RAIN_STOPPED"
stop

echo "=== Rain 6: already wet at startup ==="
wet; start tests/test.conf
sleep 2.5
check "Sensor is WET"
check "EV_RAIN_CONFIRMED"
stop

echo "=== Rain 7: no config file (FR-19) ==="
dry; start /tmp/no_such_file.conf
check "rain after 5 s | stopped after 60 s"
stop

echo "=== Rain 8: no GPIO chip ==="
rm -f $PIN
timeout 5 stdbuf -oL ./build/smartwindow manual tests/test.conf > $OUT 2>&1
check "Cannot open gpiochip0"

echo
exit $RESULT