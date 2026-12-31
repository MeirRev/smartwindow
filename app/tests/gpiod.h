/* gpiod.h - a fake libgpiod, only for the tests on the VM.
 * The VM has no GPIO pins, so every line is a pipe:
 *   rain, line 17:  /tmp/fake_rain/pin
 *   a button:       /tmp/fake_buttons/12  (the line number)
 * An LED is a regular file with 0 or 1:  /tmp/fake_leds/6
 * The test writes 0 or 1 into it, and this wakes poll(), like a real
 * change on the pin. rain.c and buttons.c do not change. */
#ifndef FAKE_GPIOD_H
#define FAKE_GPIOD_H

#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>

#define FAKE_PIN "/tmp/fake_rain/pin"
#define GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP 0

struct gpiod_chip       { int fd; };                /* fd of the rain pipe */
struct gpiod_line       { int fd; int value; };     /* value: 0 or 1  */
struct gpiod_line_event { char c; };

static struct gpiod_chip fake_chip;
static struct gpiod_line fake_lines[32];            /* one for every line number */

/* Wait for the next 0 or 1 from the test, and remember it */
static inline int fake_read(struct gpiod_line *line)
{
    char c;
    if (read(line->fd, &c, 1) != 1) return -1;
    line->value = c - '0';
    return 0;
}

/* No pipe = no chip */
static inline struct gpiod_chip *gpiod_chip_open_by_name(const char *name)
{
    (void)name;
    fake_chip.fd = open(FAKE_PIN, O_RDWR);
    return fake_chip.fd < 0 ? NULL : &fake_chip;
}

/* Every line has its own pipe. No pipe = no line */
static inline struct gpiod_line *gpiod_chip_get_line(struct gpiod_chip *chip, unsigned int number)
{
    struct gpiod_line *line = &fake_lines[number];
    if (number == 17) {                 /* rain */
        line->fd = chip->fd;
    } else if (number == 5 || number == 6 || number == 13 || number == 19 || number == 26) {   /* an LED */
        char path[40];
        snprintf(path, sizeof(path), "/tmp/fake_leds/%u", number);
        line->fd = open(path, O_WRONLY | O_CREAT, 0644);
    } else {                            /* a button */
        char path[40];
        snprintf(path, sizeof(path), "/tmp/fake_buttons/%u", number);
        line->fd = open(path, O_RDWR);
    }
    return line->fd < 0 ? NULL : line;
}

/* The first 0 or 1 is the state of the pin at startup */
static inline int gpiod_line_request_both_edges_events_flags(struct gpiod_line *line, const char *name, int flags)
{
    (void)name; (void)flags;
    return fake_read(line);
}

static inline int gpiod_line_get_value(struct gpiod_line *line)    { return line->value; }
static inline int gpiod_line_event_get_fd(struct gpiod_line *line) { return line->fd; }

static inline int gpiod_line_event_read(struct gpiod_line *line, struct gpiod_line_event *ev)
{
    (void)ev;
    return fake_read(line);
}

/* Output: write 0 or 1 at the start of the LED's file */
static inline int gpiod_line_set_value(struct gpiod_line *line, int value)
{
    return pwrite(line->fd, value ? "1" : "0", 1, 0) == 1 ? 0 : -1;
}

static inline int gpiod_line_request_output(struct gpiod_line *line, const char *name, int value)
{
    (void)name;
    return gpiod_line_set_value(line, value);
}

#endif /* FAKE_GPIOD_H */