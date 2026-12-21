# ---- Settings ----
CC        = gcc
CROSS_CC  = $(HOME)/rpi-buildroot-smartwindow/host/bin/aarch64-linux-gcc
CFLAGS    = -Wall -Wextra -g
SRCS      = indoor_temp.c config.c

PI       ?= root@10.117.246.67
SENSOR    = /sys/bus/iio/devices/iio:device0/in_temp_input

# ---- Targets ----
# First target = default: "make" builds for the VM
all: indoor_temp

# For the VM (tests with the fake file)
indoor_temp: $(SRCS) config.h
	$(CC) $(CFLAGS) -o $@ $(SRCS)

# For the Pi
indoor_temp_arm: $(SRCS) config.h
	$(CROSS_CC) $(CFLAGS) -o $@ $(SRCS)

# Controller logic test (VM only, no hardware)
test_controller: tests/test_controller.c controller.c controller.h config.h
	$(CC) $(CFLAGS) -I. -o $@ tests/test_controller.c controller.c

# Build for the Pi (if needed) and copy it there
deploy: indoor_temp_arm
	scp -O $< $(PI):/root/

# Copy (if needed) and run on the Pi with the real sensor
run: deploy
	ssh -t $(PI) /root/indoor_temp_arm

# All component tests (VM, fake sensors)
test: indoor_temp test_controller
	sh tests/run_all.sh

# One component at a time
test-indoor: indoor_temp
	sh tests/test_indoor.sh

test-controller: test_controller
	sh tests/test_controller.sh

clean:
	rm -f indoor_temp indoor_temp_arm test_controller

.PHONY: all deploy run clean test test-indoor test-controller