/* button_test.c - small check of one push button (before the real buttons code)
 * Wiring: one leg -> the GPIO pin, the diagonal leg -> GND. No resistor:
 * the internal pull-up keeps the pin at 1. Pressing connects it to GND = 0.
 * Run:  button_test        GPIO5 (pin 29)
 *       button_test 6      another GPIO: 6 (pin 31), 13 (pin 33), 19 (pin 35) */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <gpiod.h>

#define BUTTON_CHIP "gpiochip0"
#define BUTTON_LINE 5
#define DEBOUNCE_US 20000       /* 20 ms: let the contact stop shaking */

int main(int argc, char *argv[])
{
    int number = (argc == 2) ? atoi(argv[1]) : BUTTON_LINE;

    /* 1. Open the chip and take the line, like in rain.c */
    struct gpiod_chip *chip = gpiod_chip_open_by_name(BUTTON_CHIP);
    if (chip == NULL) { fprintf(stderr, "Cannot open %s: check with gpiodetect\n", BUTTON_CHIP); return 1; }

    struct gpiod_line *line = gpiod_chip_get_line(chip, number);
    if (line == NULL) { fprintf(stderr, "No line %d in %s\n", number, BUTTON_CHIP); return 1; }

    if (gpiod_line_request_both_edges_events_flags(line, "button",
                              GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0) {
        fprintf(stderr, "Line %d is busy: is another program using it?\n", number);
        return 1;
    }

    int last = gpiod_line_get_value(line);      /* 1 = released, 0 = pressed */
    int presses = 0;
    printf("Button on GPIO%d is %s. Press it (Ctrl+C to stop)\n",
           number, last == 0 ? "PRESSED" : "released");

    while (1) {
        /* 2. Sleep until the pin changes (NULL = no time limit) */
        if (gpiod_line_event_wait(line, NULL) < 0) { perror("wait"); return 1; }

        /* 3. Debounce: wait a little, then throw away all the shaking */
        usleep(DEBOUNCE_US);
        struct timespec now = { 0, 0 };
        struct gpiod_line_event ev;
        while (gpiod_line_event_wait(line, &now) > 0)
            gpiod_line_event_read(line, &ev);

        /* 4. Read the button once it is quiet. Print only a real change */
        int value = gpiod_line_get_value(line);
        if (value < 0) { fprintf(stderr, "Cannot read line %d\n", number); return 1; }
        if (value == last)
            continue;
        last = value;

        if (value == 0)
            printf("PRESSED  (%d)\n", ++presses);
        else
            printf("released\n");
    }
}