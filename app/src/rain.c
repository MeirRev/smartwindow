/* rain.c - rain sensor (FR-07, FR-08)
 * Wet for 5 s in a row   -> prints EV_RAIN_CONFIRMED
 * Dry for 1 min in a row -> prints EV_RAIN_STOPPED
 * No polling: the program sleeps until the pin changes or the timer ends. */
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <poll.h>
#include <sys/timerfd.h>
#include <gpiod.h>
#include "config.h"

/* Yellow wire: pin 11 = GPIO17. Measured: wet = 0, dry = 1 */
#define RAIN_CHIP "gpiochip0"
#define RAIN_LINE 17

/* Where we are now: the four states of the PDR state machine
 * DRY            no rain
 * MAYBE_RAIN     got wet, waiting 5 s to be sure
 * RAIN           rain confirmed
 * MAYBE_STOPPED  got dry, waiting 1 min to be sure */
enum rain_state { DRY, MAYBE_RAIN, RAIN, MAYBE_STOPPED };

/* For printing. Same order as enum rain_state */
static const char *state_name[] = { "DRY", "MAYBE_RAIN", "RAIN", "MAYBE_STOPPED" };

/* What just happened: the pin changed, or the timer ended */
enum rain_input { SENSOR_WET, SENSOR_DRY, TIMER_DONE };

/* Where we are + what happened -> the next state.
 * Only decides: does not touch the pin, the timer or the screen. */
enum rain_state get_next_state(enum rain_state state, enum rain_input input)
{
    switch (state) {
    case DRY:
        if (input == SENSOR_WET) return MAYBE_RAIN;
        break;
    case MAYBE_RAIN:                /* the 5 s timer is running */
        if (input == SENSOR_DRY) return DRY;
        if (input == TIMER_DONE) return RAIN;
        break;
    case RAIN:
        if (input == SENSOR_DRY) return MAYBE_STOPPED;
        break;
    case MAYBE_STOPPED:             /* the 1 min timer is running */
        if (input == SENSOR_WET) return RAIN;
        if (input == TIMER_DONE) return DRY;
        break;
    }
    return state;                   /* nothing to do: stay */
}

/* Start the timer: it ends once, after this many seconds.
 * Calling again starts the count over, so the time is always "in a row". */
void start_timer(int timer_fd, int seconds)
{
    struct itimerspec t = { .it_value.tv_sec = seconds };
    timerfd_settime(timer_fd, 0, &t, NULL);
}

int main(int argc, char *argv[])
{
    const char *config_path = CONFIG_PATH;
    if (argc == 2)
        config_path = argv[1];
    else if (argc > 2) {
        fprintf(stderr, "Usage: %s [config_file]\n", argv[0]);
        return 1;
    }

    struct config cfg;
    load_config(config_path, &cfg);
    printf("Rain sensor: %s line %d | rain after %d s | stopped after %d s\n",
           RAIN_CHIP, RAIN_LINE, cfg.rain_confirm_s, cfg.rain_stop_s);

    /* 1. Open the chip and take line 17 */
    struct gpiod_chip *chip = gpiod_chip_open_by_name(RAIN_CHIP);
    if (chip == NULL) { fprintf(stderr, "Cannot open %s: check with gpiodetect\n", RAIN_CHIP); return 1; }

    struct gpiod_line *line = gpiod_chip_get_line(chip, RAIN_LINE);
    if (line == NULL) { fprintf(stderr, "No line %d in %s\n", RAIN_LINE, RAIN_CHIP); return 1; }

    /* 2. Ask to be woken on every change, with the internal pull-up */
    if (gpiod_line_request_both_edges_events_flags(line, "rain",
                              GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0) {
        fprintf(stderr, "Line %d is busy: is another program using it?\n", RAIN_LINE);
        return 1;
    }

    /* 3. Read the sensor once */
    int value = gpiod_line_get_value(line);
    if (value < 0) { fprintf(stderr, "Cannot read line %d\n", RAIN_LINE); return 1; }
    printf("Sensor is %s\n", value == 0 ? "WET" : "DRY");

    /* 4. Create the timer (not running yet), and list the two things
     *    that can wake us: bells[0] = the pin, bells[1] = the timer */
    int timer_fd = timerfd_create(CLOCK_MONOTONIC, 0);
    if (timer_fd < 0) { perror("timerfd_create"); return 1; }

    struct pollfd bells[2] = {
        { .fd = gpiod_line_event_get_fd(line), .events = POLLIN },
        { .fd = timer_fd,                      .events = POLLIN },
    };

    /* 5. Startup: begin in DRY and treat the first reading as an event.
     *    Dry -> stay in DRY. Already wet -> MAYBE_RAIN */
    enum rain_state state = DRY;
    enum rain_input input = (value == 0) ? SENSOR_WET : SENSOR_DRY;

    while (1) {
        /* 6. Decide the next state. If it changed: print, start a timer */
        enum rain_state next = get_next_state(state, input);
        if (next != state) {
            printf("%s -> %s\n", state_name[state], state_name[next]);

            /* The two events the controller needs */
            if (state == MAYBE_RAIN && next == RAIN)   printf("EV_RAIN_CONFIRMED\n");
            if (state == MAYBE_STOPPED && next == DRY) printf("EV_RAIN_STOPPED\n");

            /* Only the two MAYBE states wait for time to pass */
            if (next == MAYBE_RAIN)         start_timer(timer_fd, cfg.rain_confirm_s);
            else if (next == MAYBE_STOPPED) start_timer(timer_fd, cfg.rain_stop_s);

            state = next;
        }

        /* 7. Sleep until the pin or the timer wakes us (-1 = no time limit) */
        if (poll(bells, 2, -1) < 0) { perror("poll"); return 1; }

        /* Start the timer: it ends once, after this many seconds.
        * If it is already running, the count starts again from zero.*/
        
        if (bells[0].revents) {                 /* the pin changed */
            struct gpiod_line_event ev;
            if (gpiod_line_event_read(line, &ev) < 0) { fprintf(stderr, "Cannot read the event on line %d\n", RAIN_LINE); return 1; }
            /* Read the pin ourselves: on a very short touch the event
             * can say "rising" although the pin also went down */
            value = gpiod_line_get_value(line);
            if (value < 0) { fprintf(stderr, "Cannot read line %d\n", RAIN_LINE); return 1; }
            input = (value == 0) ? SENSOR_WET : SENSOR_DRY;
        } else {                                /* the timer ended */
            uint64_t rings;                     /* how many times it ended, not used */
            if (read(timer_fd, &rings, sizeof(rings)) < 0) { perror("timer"); return 1; }
            input = TIMER_DONE;
        }
    }
}