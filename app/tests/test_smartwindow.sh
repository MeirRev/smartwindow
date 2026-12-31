#!/bin/sh
# Smart Window tests on the VM: the whole program, with fake sensors.
# Run from app/:  make test-smartwindow
# Times in tests/test.conf: temperature every 2 s, sensor failed after
# 3 bad readings, rain after 2 s, rain stopped after 4 s

INDOOR=/tmp/fake_iio/in_temp_input       # the fake indoor sensor
OUTDOOR=/tmp/fake_w1/w1_slave            # the fake outdoor sensor
PIN=/tmp/fake_rain/pin                   # the fake rain pin (a pipe)
OUT=/tmp/fake_rain/output.txt            # what the program printed
PWM=/tmp/fake_pwm/pwm2                   # the fake motor (a folder)
LEDS=/tmp/fake_leds                      # the fake LEDs (one file for each)
STATE=/tmp/fake_state                    # the saved state
RESULT=0                                 # 0 = all passed, 1 = something failed
mkdir -p /tmp/fake_iio /tmp/fake_w1 /tmp/fake_rain $LEDS $PWM
rm -f $PIN
mkfifo $PIN
exec 3<> $PIN                            # keep the pipe open during the tests

# Set the fake sensors. Temperatures in 1/1000 C
indoor()  { echo "$1" > $INDOOR; }
outdoor() { printf '00 01 7f 80 7f ff\n t=%s\n' "$1" > $OUTDOOR; }
wet()     { printf 0 >&3; }
dry()     { printf 1 >&3; }

# Start the program in mode $1, with no saved state. It never stops by itself.
start() {
    rm -f $STATE
    restart "$1"
}
# Start again, and keep the saved state from the last run.
# stdbuf -oL: write every line to the file at once.
restart() {
    stdbuf -oL ./build/smartwindow "$1" tests/test.conf > $OUT 2>&1 &
    PID=$!
    sleep 1
}
stop() {
    kill $PID
    wait $PID 2> /dev/null
}

# check "what we test" "text that must be in the output"
# In the text, .* means "anything here"
check() {
    if grep -q -e "$2" $OUT; then
        echo "PASS: $1"
    else
        echo "FAIL: $1 (not found: $2)"
        RESULT=1
    fi
}

# check_motor "what we test" pulse: did the motor get this pulse?
check_motor() {
    if [ "$(cat $PWM/duty_cycle)" = "$2" ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1 (pulse $(cat $PWM/duty_cycle), not $2)"
        RESULT=1
    fi
}

# check_leds "what we test" "Open/Close Rain Summer Winter red": 1 = on
check_leds() {
    NOW=$(cd $LEDS && echo $(cat 23) $(cat 24) $(cat 25) $(cat 26) $(cat 16))
    if [ "$NOW" = "$2" ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1 (LEDs $NOW, not $2)"
        RESULT=1
    fi
}

# Test:   winter, 20 C outside, then 15 C
# Expect: opens, then closes
echo "=== 1: winter, warm then cold (FR-02, FR-03) ==="
indoor 22000; outdoor 20000; dry; start winter
check "20 C outside opens"  "EV_OUTDOOR_TEMP 20.00.*-> OPEN"
outdoor 15000; sleep 2.5
check "15 C outside closes" "EV_OUTDOOR_TEMP 15.00.*-> CLOSED"
stop

# Test:   winter, 20 C outside, rain starts and stops
# Expect: closes, then opens again
echo "=== 2: winter, still warm after the rain (FR-06..FR-08) ==="
outdoor 20000; dry; start winter
check "open before the rain" "EV_OUTDOOR_TEMP 20.00.*-> OPEN"
wet; sleep 2.5
check "rain closes" "EV_RAIN_CONFIRMED.*-> CLOSED"
dry; sleep 4.5
check "rain stopped and warm: opens" "EV_RAIN_STOPPED.*-> OPEN (temperature"
stop

# Test:   winter, rain starts, gets cold (15 C), rain stops
# Expect: stays closed
echo "=== 3: winter, cold after the rain (FR-03, FR-08) ==="
outdoor 20000; dry; start winter
wet; sleep 2.5
outdoor 15000; dry; sleep 4.5
check "rain stopped but cold: stays closed" "EV_RAIN_STOPPED.*-> CLOSED (temperature"
stop

# Test:   summer, rain starts and stops, 25 C inside, 20 C outside
# Expect: closes, then opens again
echo "=== 4: summer, cooler outside after the rain (FR-04, FR-08) ==="
indoor 25000; outdoor 20000; dry; start summer
wet; sleep 2.5
check "rain closes" "EV_RAIN_CONFIRMED.*-> CLOSED"
dry; sleep 4.5
check "rain stopped and cooler outside: opens" "EV_RAIN_STOPPED.*-> OPEN (temperature"
stop

# Test:   window open, indoor sensor stops answering, then 15 C outside
# Expect: manual, window stays open, outdoor sensor still works, red LED on
echo "=== 5: indoor sensor fails: manual (FR-16, FR-17) ==="
indoor 22000; outdoor 20000; dry; start winter
check_leds "LEDs: Winter and Rain" "0 1 0 1 0"
: > $INDOOR; sleep 6.5                   # empty file = no answer. 3 readings * 2 s
check "3 bad readings: failed"        "Indoor sensor FAILED after 3"
check "goes to manual, window stays"  "EV_INDOOR_FAILED.*-> OPEN (sensor failed: manual"
check_leds "LEDs: Open/Close, Rain and red" "1 1 0 0 1"
outdoor 15000; sleep 2.5
check "outdoor thread still works"  "Outdoor: 15.00 C"
check_motor "manual: cold does not close" 2000000
stop

# Test:   summer, 25 C inside, 20 C outside
# Expect: opens, Summer LED on
echo "=== 6: summer, cooler outside (FR-04) ==="
indoor 25000; outdoor 20000; dry; start summer
check "5 C cooler outside opens" "-> OPEN"
check_leds "LEDs: Summer and Rain" "0 1 1 0 0"
stop

# Test:   manual, 20 C outside
# Expect: stays closed, Open/Close LED on
echo "=== 7: manual: temperature does not move the window (FR-14) ==="
indoor 22000; outdoor 20000; dry; start manual
check "20 C outside was measured" "Outdoor: 20.00 C"
check_motor "the window stays closed" 1000000
check_leds "LEDs: Open/Close and Rain" "1 1 0 0 0"
stop

# Test:   winter, 20 C outside, then 15 C. Give the window time to move
# Expect: the motor really opens it, then really closes it
echo "=== 8: the motor follows the controller ==="
indoor 22000; outdoor 20000; dry; start winter; sleep 3
check_motor "warm: the window is open"   2000000
outdoor 15000; sleep 5.5                 # next reading (2 s) + movement (3 s)
check_motor "cold: the window is closed" 1000000
stop

# Test:   winter, window open, then the program starts again
# Expect: still winter, and the window is open from the first second
echo "=== 9: start again: same mode, same window (FR-15) ==="
outdoor 20000; dry; start winter; sleep 3; stop
dry; restart manual
check_leds "LEDs: still Winter and Rain" "0 1 0 1 0"
check_motor "the window did not close"   2000000
stop

# Test:   saved state with close-on-rain off
# Expect: Rain LED off
echo "=== 10: start again: close-on-rain stays off (FR-15) ==="
printf 'mode = manual\nclose_on_rain = 0\nwindow = closed\n' > $STATE
dry; restart manual
check_leds "LEDs: only Open/Close" "1 0 0 0 0"
stop

# Test:   winter, window open, then the service crashes (kill -9)
# Expect: the guard starts it again: still winter, window open, and it works
echo "=== 11: the guard starts a crashed service again ==="
outdoor 20000; dry; start winter; sleep 3
dry; pkill -9 -P $PID; sleep 2.5         # -P: only the service, not the guard
check "the guard noticed"         "Guard: the service stopped"
check_leds "LEDs: still Winter and Rain" "0 1 0 1 0"
check_motor "the window did not close"   2000000
outdoor 15000; sleep 2.5
check "the new service works"     "EV_OUTDOOR_TEMP 15.00.*-> CLOSED"
stop

# Test:   no rain pin. Last, because it removes the fake pins
# Expect: error message, temperature still opens the window
echo "=== 12: no rain GPIO: the other sensors keep working ==="
rm -f $PIN; outdoor 20000; start winter
check "clear error"          "Cannot open gpiochip0"
check "temperature still opens" "EV_OUTDOOR_TEMP 20.00.*-> OPEN"
stop

echo
[ $RESULT = 0 ] && echo "ALL PASSED" || echo "SOME TESTS FAILED"
exit $RESULT