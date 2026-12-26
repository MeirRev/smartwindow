# ---- Settings ----
CC        = gcc
CROSS_CC  = $(HOME)/rpi-buildroot-smartwindow/host/bin/aarch64-linux-gcc
CFLAGS    = -Wall -Wextra -g -Isrc
IN_SRCS   = src/indoor_temp.c src/config.c
OUT_SRCS  = src/outdoor_temp.c src/config.c
RAIN_SRCS = src/rain.c src/config.c
BUILD     = build

PI       ?= root@10.117.246.67

# Code is in src/, everything that is built goes to build/
# First target = default: "make" builds for the VM
all: $(BUILD)/indoor_temp $(BUILD)/outdoor_temp $(BUILD)/rain

# ---- Indoor sensor (BME280) ----
# For the VM (tests with a fake sensor file)
$(BUILD)/indoor_temp: $(IN_SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(IN_SRCS)

# For the Pi
$(BUILD)/indoor_temp_arm: $(IN_SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -o $@ $(IN_SRCS)

# Copy and run on the Pi with the real sensor
run-indoor: $(BUILD)/indoor_temp_arm
	scp -O $< $(PI):/root/
	ssh -t $(PI) /root/indoor_temp_arm

# ---- Outdoor sensor (DS18B20) ----
# For the VM (tests with a fake sensor file)
$(BUILD)/outdoor_temp: $(OUT_SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OUT_SRCS)

# For the Pi
$(BUILD)/outdoor_temp_arm: $(OUT_SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -o $@ $(OUT_SRCS)

# Copy and run on the Pi with the real sensor
run-outdoor: $(BUILD)/outdoor_temp_arm
	scp -O $< $(PI):/root/
	ssh -t $(PI) /root/outdoor_temp_arm

# ---- Rain sensor (Grove water sensor) ----
# For the VM (tests with a fake pin: -Itests finds tests/gpiod.h)
$(BUILD)/rain: $(RAIN_SRCS) src/config.h tests/gpiod.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Itests -o $@ $(RAIN_SRCS)

# For the Pi (the real libgpiod)
$(BUILD)/rain_arm: $(RAIN_SRCS) src/config.h
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CFLAGS) -o $@ $(RAIN_SRCS) -lgpiod

# Copy and run on the Pi with the real sensor
run-rain: $(BUILD)/rain_arm
	scp -O $< $(PI):/root/
	ssh -t $(PI) /root/rain_arm

# ---- Controller (logic only, no hardware) ----
$(BUILD)/test_controller: tests/test_controller.c src/controller.c src/controller.h src/config.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_controller.c src/controller.c

# ---- Tests (on the VM) ----
# All components
test: $(BUILD)/indoor_temp $(BUILD)/outdoor_temp $(BUILD)/rain $(BUILD)/test_controller
	sh tests/run_all.sh

# One component at a time
test-indoor: $(BUILD)/indoor_temp
	sh tests/test_indoor.sh

test-outdoor: $(BUILD)/outdoor_temp
	sh tests/test_outdoor.sh

test-rain: $(BUILD)/rain
	sh tests/test_rain.sh

test-controller: $(BUILD)/test_controller
	sh tests/test_controller.sh

# ---- Clean ----
clean:
	rm -rf $(BUILD)

.PHONY: all run-indoor run-outdoor run-rain test test-indoor test-outdoor test-rain test-controller clean