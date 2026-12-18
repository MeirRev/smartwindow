# ---- Settings ----
CC        = gcc
CROSS_CC  = $(HOME)/rpi-buildroot-smartwindow/host/bin/aarch64-linux-gcc
CFLAGS    = -Wall -Wextra -g

PI        = root@10.49.68.67
SENSOR    = /sys/bus/iio/devices/iio:device0/in_temp_input

# ---- Targets ----
# First target = default: "make" builds for the VM
all: indoor_temp

# For the VM (tests with the fake file)
indoor_temp: indoor_temp.c config.h
	$(CC) $(CFLAGS) -o $@ $<

# For the Pi
indoor_temp_arm: indoor_temp.c config.h
	$(CROSS_CC) $(CFLAGS) -o $@ $<

# Build for the Pi (if needed) and copy it there
deploy: indoor_temp_arm
	scp -O $< $(PI):/root/

# Copy (if needed) and run on the Pi with the real sensor
run: deploy
	ssh -t $(PI) /root/indoor_temp_arm $(SENSOR)

clean:
	rm -f indoor_temp indoor_temp_arm

.PHONY: all deploy run clean