/* indoor_temp.c - indoor temperature thread: BME280 on I2C (FR-16)
 * Talks to the sensor directly and measures only the temperature.
 * All register numbers are from the BME280 datasheet. */
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include "queue.h"

#define BME280_ADDRESS 0x76

#define REG_CALIB      0x88     /* 6 bytes: T1, T2, T3, made in the factory */
#define REG_CTRL_HUM   0xF2     /* humidity settings */
#define REG_CTRL_MEAS  0xF4     /* temperature and pressure settings */
#define REG_TEMP       0xFA     /* 3 bytes: the measurement */

#define NO_MEASUREMENT 0x80000  /* what REG_TEMP has before the first measurement */

/* Send the bytes in out. Then, if in_len is not 0, read in_len bytes into in */
static int transfer(int fd, uint8_t *out, int out_len, uint8_t *in, int in_len)
{
    struct i2c_msg msgs[2] = {
        { .addr = BME280_ADDRESS, .flags = 0,        .len = out_len, .buf = out },
        { .addr = BME280_ADDRESS, .flags = I2C_M_RD, .len = in_len,  .buf = in  },
    };

    struct i2c_rdwr_ioctl_data data;
    data.msgs = msgs;           /* where the messages are */
    if (in_len > 0)
        data.nmsgs = 2;         /* send, then receive */
    else
        data.nmsgs = 1;         /* only send */

    /* Only here the bytes really move on the wires */
    if (ioctl(fd, I2C_RDWR, &data) < 0)
        return -1;
    return 0;
}

static int read_temp(const char *bus, double *temp)
{
    int fd = open(bus, O_RDWR);
    if (fd < 0) { fprintf(stderr, "Cannot open %s: check indoor_sensor in smartwindow.conf\n", bus); return -1; }

    /* 1. Humidity off (0x00). Then one measurement: temperature once,
     *    pressure off, and back to sleep (0x21 = 001 000 01) */
    uint8_t measure[4] = { REG_CTRL_HUM, 0x00, REG_CTRL_MEAS, 0x21 };
    int result = transfer(fd, measure, 4, NULL, 0);
    usleep(10000);              /* it takes up to 4 ms */

    /* 2. Read the calibration numbers and the measurement */
    uint8_t calib_reg = REG_CALIB, temp_reg = REG_TEMP;
    uint8_t c[6], m[3];
    if (result == 0) result = transfer(fd, &calib_reg, 1, c, 6);
    if (result == 0) result = transfer(fd, &temp_reg, 1, m, 3);
    close(fd);
    if (result != 0) { fprintf(stderr, "No answer: check the SDA and SCL wires\n"); return -1; }

    /* 3. Build the numbers from the bytes. The calibration is low byte first,
     *    the measurement is 20 bits, high byte first */
    uint16_t t1 = c[0] | (c[1] << 8);
    int16_t  t2 = c[2] | (c[3] << 8);
    int16_t  t3 = c[4] | (c[5] << 8);
    int raw = (m[0] << 12) | (m[1] << 4) | (m[2] >> 4);
    if (raw == NO_MEASUREMENT) { fprintf(stderr, "No measurement: check the 3.3V and GND wires\n"); return -1; }

    /* 4. From raw to degrees C: the formula in the datasheet, with doubles */
    double a = (raw / 16384.0 - t1 / 1024.0) * t2;
    double b = raw / 131072.0 - t1 / 8192.0;
    double t = (a + b * b * t3) / 5120.0;

    if (t < -20.0 || t > 60.0) { fprintf(stderr, "Out of range (%.2f C): check the sensor and its wires\n", t); return -1; }
    *temp = t;
    return 0;
}

void *indoor_thread(void *arg) 
{
    const struct config *cfg = arg;
    printf("Sensor: %s | every %d s | fail after %d\n",
       cfg->indoor_sensor, cfg->temp_read_s, cfg->max_failures);

    double last_valid = 0.0; int has_valid = 0; int failures = 0;
    while (1) {
        double t;
        if (read_temp(cfg->indoor_sensor, &t) == 0) {
            failures = 0; has_valid = 1; last_valid = t;
            printf("Indoor: %.2f C\n", last_valid);
            queue_push((struct event){ EV_INDOOR_TEMP, t });
        } else {
            failures++;
            if (failures >= cfg->max_failures) {
                fprintf(stderr, "Indoor sensor FAILED after %d consecutive errors\n", failures);
                queue_push((struct event){ .type = EV_INDOOR_FAILED });
                return NULL;    /* only this thread ends */
            }
            if (has_valid)
                printf("Indoor: %.2f C (read failed %d/%d, using last valid value)\n",
                       last_valid, failures, cfg->max_failures);
            else
                printf("Indoor: no valid reading yet (read failed %d/%d)\n",
                       failures, cfg->max_failures);
        }
        sleep(cfg->temp_read_s);
    }
}