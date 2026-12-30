/* leds.c - the LEDs (FR-11): each one shows a mode, a setting or a fault
 * Wiring: GPIO pin -> 220 ohm -> long leg, short leg -> GND. 1 = on. */
#include <stdio.h>
#include <gpiod.h>
#include "controller.h"

#define LED_CHIP "gpiochip0"
#define NUM_LEDS 5

/* Everything about one LED. gpio is set here, line at startup */
static struct {
    int gpio;
    struct gpiod_line *line;
} leds[NUM_LEDS] = {
    { .gpio = 23 },     /* pin 16: Open/Close = manual mode */
    { .gpio = 24 },     /* pin 18: Rain = close-on-rain is on */
    { .gpio = 25 },     /* pin 22: Summer */
    { .gpio = 26 },     /* pin 37: Winter */
    { .gpio = 16 },     /* pin 36: red = a temperature sensor failed */
};

/* Take all the lines as outputs, all off */
void leds_init(void)
{
    struct gpiod_chip *chip = gpiod_chip_open_by_name(LED_CHIP);
    if (chip == NULL) { fprintf(stderr, "Cannot open %s: check with gpiodetect\n", LED_CHIP); return; }

    for (int i = 0; i < NUM_LEDS; i++) {
        leds[i].line = gpiod_chip_get_line(chip, leds[i].gpio);
        if (leds[i].line == NULL) { fprintf(stderr, "No line %d in %s\n", leds[i].gpio, LED_CHIP); return; }

        if (gpiod_line_request_output(leds[i].line, "led", 0) < 0) {
            fprintf(stderr, "Line %d is busy: is another program using it?\n", leds[i].gpio);
            return;
        }
    }
}

/* Show the state on the LEDs. Called at startup and after every event */
void leds_update(const struct ctrl_state *s)
{
    /* Same order as leds[] */
    int on[NUM_LEDS] = {
        s->mode == MANUAL,
        s->close_on_rain,
        s->mode == SUMMER,
        s->mode == WINTER,
        !s->indoor_ok || !s->outdoor_ok,    /* red: one of them failed */
    };

    for (int i = 0; i < NUM_LEDS; i++)
        if (leds[i].line != NULL)           /* NULL = leds_init failed */
            gpiod_line_set_value(leds[i].line, on[i]);
}