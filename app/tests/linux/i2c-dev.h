/* i2c-dev.h - a fake BME280, only for the tests on the VM.
 * The VM has no I2C sensor, so the test writes into a regular file:
 *   21500   the temperature, in 1/1000 C
 *   reset   the sensor lost its power: it answers, but has no measurement
 *   empty   no answer
 * indoor_temp.c does not change: it calls ioctl(), and gets fake_ioctl(). */
#ifndef FAKE_I2C_DEV_H
#define FAKE_I2C_DEV_H

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <linux/i2c.h>

#define I2C_RDWR 0x0707
struct i2c_rdwr_ioctl_data { struct i2c_msg *msgs; unsigned int nmsgs; };

static inline int fake_ioctl(int fd, unsigned long request, struct i2c_rdwr_ioctl_data *data)
{
    (void)request;
    char text[32] = "";
    if (pread(fd, text, sizeof(text) - 1, 0) <= 0) return -1;   /* no answer */
    if (data->nmsgs == 1) return 1;                             /* settings: accept */

    /* T1 = 10240, T2 = 20480, T3 = 0: with these, raw = (C + 40) * 4096 */
    static const unsigned char calib[6] = { 0x00, 0x28, 0x00, 0x50, 0x00, 0x00 };
    int raw = (atoi(text) / 1000.0 + 40) * 4096 + 0.5;
    if (strncmp(text, "reset", 5) == 0) raw = 0x80000;
    unsigned char temp[3] = { raw >> 12, raw >> 4, raw << 4 };

    int reg = data->msgs[0].buf[0];
    memcpy(data->msgs[1].buf, reg == 0x88 ? calib : temp, data->msgs[1].len);
    return 2;
}
#define ioctl fake_ioctl

#endif /* FAKE_I2C_DEV_H */