/* buttons.c - buttons thread (FR-11): four push buttons, one event each
 * Wiring: one leg -> the GPIO pin, the diagonal leg -> GND.
 * Internal pull-up: released = 1, pressed = 0. */
#include <stdio.h>
#include <poll.h>
#include <gpiod.h>
#include "queue.h"

#define BUTTON_CHIP "gpiochip0"
#define NUM_BUTTONS 4
#define DEBOUNCE_MS 20      /* NFR-02 */

/* Everything about one button. gpio and event are set here, the rest at startup */
static struct {
    int gpio;
    enum event_type event;      /* what it tells the controller */
    struct gpiod_line *line;
    int last;                   /* 1 = released, 0 = pressed */
} buttons[NUM_BUTTONS] = {
    { .gpio = 12, .event = EV_BTN_OPEN_CLOSE },     /* pin 32 */
    { .gpio = 21, .event = EV_BTN_RAIN       },     /* pin 40 */
    { .gpio = 16, .event = EV_BTN_SUMMER     },     /* pin 36 */
    { .gpio = 20, .event = EV_BTN_WINTER     },     /* pin 38 */
};

void *buttons_thread(void *arg)
{
    (void)arg;      /* no settings needed */

    struct pollfd bells[NUM_BUTTONS];

    /* 1. Open the chip */
    struct gpiod_chip *chip = gpiod_chip_open_by_name(BUTTON_CHIP);
    if (chip == NULL) { fprintf(stderr, "Cannot open %s: check with gpiodetect\n", BUTTON_CHIP); return NULL; }

    /* 2. Take the four lines, like the one line in rain.c */
    for (int i = 0; i < NUM_BUTTONS; i++) {
        buttons[i].line = gpiod_chip_get_line(chip, buttons[i].gpio);
        if (buttons[i].line == NULL) { fprintf(stderr, "No line %d in %s\n", buttons[i].gpio, BUTTON_CHIP); return NULL; }

        if (gpiod_line_request_both_edges_events_flags(buttons[i].line, "button",
                                  GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0) {
            fprintf(stderr, "Line %d is busy: is another program using it?\n", buttons[i].gpio);
            return NULL;
        }
        buttons[i].last = gpiod_line_get_value(buttons[i].line);
        bells[i].fd = gpiod_line_event_get_fd(buttons[i].line);
        bells[i].events = POLLIN;
    }
    printf("Buttons: ready\n");

    while (1) {
        /* 3. Sleep until a pin changes (-1 = no time limit) */
        if (poll(bells, NUM_BUTTONS, -1) < 0) { perror("poll"); return NULL; }

        for (int i = 0; i < NUM_BUTTONS; i++) {
            if (bells[i].revents == 0)
                continue;           /* not this button */

            /* 4. Debounce: throw away changes until 20 ms pass without one */
            struct gpiod_line_event ev;
            do {
                if (gpiod_line_event_read(buttons[i].line, &ev) < 0) { fprintf(stderr, "Cannot read the event on line %d\n", buttons[i].gpio); return NULL; }
            } while (poll(&bells[i], 1, DEBOUNCE_MS) > 0);

            /* 5. The pin is quiet: read it. Only released -> pressed counts */
            int value = gpiod_line_get_value(buttons[i].line);
            if (value < 0) { fprintf(stderr, "Cannot read line %d\n", buttons[i].gpio); return NULL; }
            if (buttons[i].last == 1 && value == 0)
                queue_push((struct event){ .type = buttons[i].event });
            buttons[i].last = value;
        }
    }
}