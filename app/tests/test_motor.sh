#!/bin/sh
# Motor tests on the VM - no motor needed: the PWM is a fake folder.
# Run from app/:  make test-motor
# Closed = 1000000, open = 2000000 (tests/test.conf)

PWM=/tmp/fake_pwm                        # the fake PWM folder
PIN=/tmp/fake_rain/pin                   # the fake rain pin (a pipe)
OUT=/tmp/fake_pwm/output.txt             # what the program printed
RESULT=0                                 # 0 = all passed, 1 = something failed
mkdir -p $PWM /tmp/fake_iio /tmp/fake_w1 /tmp/fake_rain
rm -f $PIN
mkfifo $PIN
exec 3<> $PIN                            # keep the pipe open during the tests
echo 22000 > /tmp/fake_iio/in_temp_input
printf '00 01 7f 80 7f ff\n t=20000\n' > /tmp/fake_w1/w1_slave   # 20 C: winter opens

wet() { printf 0 >&3; }
dry() { printf 1 >&3; }

# Start the program: $1 = mode, $2 = config file
start() {
    rm -f /tmp/fake_state                # no saved state: starts closed
    dry
    stdbuf -oL ./build/smartwindow "$1" "$2" > $OUT 2>&1 &
    PID=$!
}
stop() {
    kill $PID
    wait $PID 2> /dev/null
}

# check "what we test" value min max: PASS if min <= value <= max
check() {
    if [ "$2" -ge "$3" ] && [ "$2" -le "$4" ]; then
        echo "PASS: $1 ($2)"
    else
        echo "FAIL: $1 ($2, not in $3..$4)"
        RESULT=1
    fi
}
pulse() { cat $PWM/pwm2/duty_cycle; }

# Test:   start in manual mode
# Expect: a pulse every 20 ms, window closed, PWM on
echo "=== Motor 1: startup (FR-14) ==="
rm -rf $PWM/pwm2; mkdir $PWM/pwm2
start manual tests/test.conf; sleep 1
check "period 20 ms" "$(cat $PWM/pwm2/period)" 20000000 20000000
check "closed"       "$(pulse)"                1000000  1000000
check "PWM is on"    "$(cat $PWM/pwm2/enable)" 1        1
stop

# Test:   move_time_s = 1 in the config file, window opens
# Expect: still takes 3 s: on the way after 2.5 s, open after 3.5 s
echo "=== Motor 2: never faster than 3 s (FR-13) ==="
cp tests/test.conf $PWM/fast.conf
echo "move_time_s = 1" >> $PWM/fast.conf
start winter $PWM/fast.conf; sleep 2.5
check "after 2.5 s: still moving" "$(pulse)" 1500000 1999999
sleep 1
check "after 3.5 s: open"         "$(pulse)" 2000000 2000000
stop

# Test:   rain is confirmed (2 s) while the window is opening
# Expect: turns back before it is open, and closes
echo "=== Motor 3: rain in the middle of opening (FR-09, NFR-04) ==="
start winter tests/test.conf; wet; sleep 5
check "never got to open" "$(grep -c 'at 90 degrees' $OUT)" 0 0
check "closed"            "$(pulse)" 1000000 1000000
check "it did move"       "$(grep -c 'at 0 degrees' $OUT)" 1 1
stop

# Test:   servo_open_ns = 5700 in the config file, below the servo limit
# Expect: clear error, and no pulse is sent to the servo
echo "=== Motor 4: wrong pulse in the config file ==="
rm -rf $PWM/pwm2; mkdir $PWM/pwm2
sed 's|^servo_open_ns.*|servo_open_ns = 5700|' tests/test.conf > $PWM/wrong.conf
start winter $PWM/wrong.conf; sleep 1
check "clear error"   "$(grep -c 'Servo pulse out of range' $OUT)" 1 1
check "no pulse sent" "$(ls $PWM/pwm2 | wc -l)" 0 0
stop

# Test:   no PWM folder
# Expect: clear error, and the controller keeps working
echo "=== Motor 5: no PWM ==="
rm -rf $PWM/pwm2
sed 's|^servo_pwm.*|servo_pwm = /tmp/no_such_pwm|' tests/test.conf > $PWM/none.conf
start winter $PWM/none.conf; sleep 1
check "clear error"              "$(grep -c 'Motor is not working' $OUT)" 1 1
check "controller still decides" "$(grep -c 'EV_OUTDOOR_TEMP.*-> OPEN' $OUT)" 1 9
stop

echo
[ $RESULT = 0 ] && echo "ALL PASSED" || echo "SOME TESTS FAILED"
exit $RESULT