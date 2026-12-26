/* gpiod.h - a fake libgpiod, only for the rain tests on the VM.
 * The VM has no GPIO pins, so "line 17" is a pipe: /tmp/fake_rain/pin
 * The test writes 0 (wet) or 1 (dry) into it, and this wakes poll(),
 * like a real change on the pin. rain.c itself does not change. */
#ifndef FAKE_GPIOD_H
#define FAKE_GPIOD_H

#include <fcntl.h>
#include <unistd.h>

#define FAKE_PIN "/tmp/fake_rain/pin"
#define GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP 0

struct gpiod_chip       { int fd; };                /* fd of the pipe */
struct gpiod_line       { int fd; int value; };     /* value: 0 or 1  */
struct gpiod_line_event { char c; };

static struct gpiod_chip fake_chip;
static struct gpiod_line fake_line;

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

static inline struct gpiod_line *gpiod_chip_get_line(struct gpiod_chip *chip, unsigned int number)
{
    (void)number;
    fake_line.fd = chip->fd;
    return &fake_line;
}

/* The first 0 or 1 is the state of the sensor at startup */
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

#endif /* FAKE_GPIOD_H */