# ---- Settings ----
CC        = gcc
CROSS_CC  = $(HOME)/rpi-buildroot-smartwindow/host/bin/aarch64-linux-gcc
CFLAGS    = -Wall -Wextra -g -Isrc
SRCS      = src/indoor_temp.c src/config.c
BUILD     = build

PI       ?= root@10.117.246.67
SENSOR    = /sys/bus/iio/devices/iio:device0/in_temp_input

# ---- Targets ----
# Code is in src/, everything that is built goes to build/
# First target = default: "make" builds for the VM
all: $(BUILD)/indoor_temp

# For the VM (tests with the fake file)
$(BUILD)/indoor_temp: $(SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

# For the Pi
$(BUILD)/indoor_temp_arm: $(SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -o $@ $(SRCS)

# Controller logic test (VM only, no hardware)
$(BUILD)/test_controller: tests/test_controller.c src/controller.c src/controller.h src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_controller.c src/controller.c

# Build for the Pi (if needed) and copy it there
deploy: $(BUILD)/indoor_temp_arm
	scp -O $< $(PI):/root/

# Copy (if needed) and run on the Pi with the real sensor
run: deploy
	ssh -t $(PI) /root/indoor_temp_arm

# All component tests (VM, fake sensors)
test: $(BUILD)/indoor_temp $(BUILD)/test_controller
	sh tests/run_all.sh

# One component at a time
test-indoor: $(BUILD)/indoor_temp
	sh tests/test_indoor.sh

test-controller: $(BUILD)/test_controller
	sh tests/test_controller.sh

clean:
	rm -rf $(BUILD)

.PHONY: all deploy run clean test test-indoor test-controller