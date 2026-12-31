# ---- Settings ----
CC        = gcc
CROSS_CC  = $(HOME)/rpi-buildroot-smartwindow/host/bin/aarch64-linux-gcc
CFLAGS    = -Wall -Wextra -g -Isrc
SW_SRCS   = src/main.c src/queue.c src/controller.c src/indoor_temp.c src/outdoor_temp.c src/rain.c src/config.c src/motor.c src/buttons.c src/leds.c src/state.c
BUILD     = build

PI       ?= root@10.211.164.67

# Code is in src/, everything that is built goes to build/
# First target = default: "make" builds for the VM
all: $(BUILD)/smartwindow

# ---- Controller (logic only, no hardware) ----
$(BUILD)/test_controller: tests/test_controller.c src/controller.c src/controller.h src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_controller.c src/controller.c

# ---- Event queue (logic only, no hardware) ----
$(BUILD)/test_queue: tests/test_queue.c src/queue.c src/queue.h src/controller.h src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -pthread -o $@ tests/test_queue.c src/queue.c

# ---- Smart Window: the whole program ----
# For the VM (tests with fake sensors: -Itests finds tests/gpiod.h and tests/linux/i2c-dev.h)
$(BUILD)/smartwindow: $(SW_SRCS) src/queue.h src/controller.h src/config.h tests/gpiod.h tests/linux/i2c-dev.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Itests -pthread -o $@ $(SW_SRCS)

# Short name: "make smartwindow"
smartwindow: $(BUILD)/smartwindow

# For the Pi (the real libgpiod)
$(BUILD)/smartwindow_arm: $(SW_SRCS) src/queue.h src/controller.h src/config.h
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -pthread -o $@ $(SW_SRCS) -lgpiod

# Copy and run on the Pi with the real sensors
# Another mode:  make run-smartwindow MODE=summer
MODE ?= winter
CONF = ../br/rootfs-overlay/etc/smartwindow.conf
run-smartwindow: $(BUILD)/smartwindow_arm
	scp -O $< $(CONF) $(PI):/root/
	ssh -t $(PI) "/etc/init.d/S99smartwindow stop; mv /root/smartwindow.conf /etc/ && /root/smartwindow_arm $(MODE)"

# Install on the Pi: the program that starts by itself at boot
INIT = ../br/rootfs-overlay/etc/init.d/S99smartwindow
install-smartwindow: $(BUILD)/smartwindow_arm
	scp -O $< $(CONF) $(INIT) $(PI):/root/
	ssh $(PI) "/root/S99smartwindow stop; mv /root/smartwindow_arm /usr/bin/smartwindow && mv /root/smartwindow.conf /etc/ && mv /root/S99smartwindow /etc/init.d/ && sync && /etc/init.d/S99smartwindow start"

# ---- Tests (on the VM) ----
# All components
test: $(BUILD)/smartwindow $(BUILD)/test_controller $(BUILD)/test_queue
	sh tests/run_all.sh

# One component at a time
test-indoor: $(BUILD)/smartwindow
	sh tests/test_indoor.sh

test-outdoor: $(BUILD)/smartwindow
	sh tests/test_outdoor.sh

test-rain: $(BUILD)/smartwindow
	sh tests/test_rain.sh

# ---- One button: a small check on the Pi ----
$(BUILD)/button_test_arm: tests/button_test.c
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -o $@ $< -lgpiod

run-button: $(BUILD)/button_test_arm
	scp -O $< $(PI):/root/
	ssh -t $(PI) /root/button_test_arm

test-controller: $(BUILD)/test_controller
	sh tests/test_controller.sh

test-queue: $(BUILD)/test_queue
	sh tests/test_queue.sh

# ---- Motor (a fake PWM folder, no hardware) ----
test-motor: $(BUILD)/smartwindow
	sh tests/test_motor.sh

test-smartwindow: $(BUILD)/smartwindow
	sh tests/test_smartwindow.sh

# ---- Board terminal ----
# Over WiFi
ssh:
	ssh -t $(PI)

# Over the USB cable (works without WiFi). Exit: Ctrl+A, then X
console:
	sudo minicom -D /dev/ttyUSB0 -b 115200

# ---- Clean ----
clean:
	rm -rf $(BUILD)

.PHONY: all smartwindow run-smartwindow install-smartwindow run-button test test-indoor test-outdoor test-rain test-controller test-queue test-motor test-smartwindow ssh console clean