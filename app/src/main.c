/* main.c - Smart Window: starts the threads and runs the controller
 * (slide 26 of the PDR).
 * Usage: smartwindow [manual|winter|summer] [config_file] */
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "queue.h"

/* The sensor threads, from indoor_temp.c, outdoor_temp.c and rain.c */
void *indoor_thread(void *arg);
void *outdoor_thread(void *arg);
void *rain_thread(void *arg);

/* The motor, from motor.c */
void *motor_thread(void *arg);
void motor_set_target(int angle);

/* The four buttons, from buttons.c */
void *buttons_thread(void *arg);

/* The LEDs, from leds.c */                             
void leds_init(void);                                  
void leds_update(const struct ctrl_state *s); 

/* For printing. Same order as enum event_type in controller.h */
static const char *event_name[] = {
    "EV_INDOOR_TEMP", "EV_OUTDOOR_TEMP", "EV_INDOOR_FAILED",
    "EV_OUTDOOR_FAILED", "EV_RAIN_CONFIRMED", "EV_RAIN_STOPPED",
    "EV_BTN_WINTER", "EV_BTN_SUMMER", "EV_BTN_OPEN_CLOSE", "EV_BTN_RAIN"
};

int main(int argc, char *argv[])
{
    const char *mode        = (argc >= 2) ? argv[1] : "manual";
    const char *config_path = (argc >= 3) ? argv[2] : CONFIG_PATH;

    /* 1. Read the settings once. All the threads share them */
    struct config cfg;
    load_config(config_path, &cfg);

    /* 2. No buttons yet: the word plays the button press */
    if (strcmp(mode, "winter") == 0)
        queue_push((struct event){ .type = EV_BTN_WINTER });
    else if (strcmp(mode, "summer") == 0)
        queue_push((struct event){ .type = EV_BTN_SUMMER });
    else if (strcmp(mode, "manual") != 0) {
        fprintf(stderr, "Usage: %s [manual|winter|summer] [config_file]\n", argv[0]);
        return 1;
    }

    /* 3. Start the sensors and the motor */
    pthread_t indoor, outdoor, rain, motor , buttons;
    if (pthread_create(&indoor,  NULL, indoor_thread,  &cfg) != 0 ||
        pthread_create(&outdoor, NULL, outdoor_thread, &cfg) != 0 ||
        pthread_create(&rain,    NULL, rain_thread,    &cfg) != 0 ||
        pthread_create(&motor,   NULL, motor_thread,   &cfg) != 0||
        pthread_create(&buttons,   NULL, buttons_thread,   &cfg) != 0) {
        fprintf(stderr, "Cannot start the threads\n");
        return 1;
    }

    /* 4. The controller: one event at a time, forever */
    struct ctrl_state ctrl;
    controller_init(&ctrl);
    leds_init();         /* prepare the LED pins, all off */
    leds_update(&ctrl);  /* turn on the LEDs of the starting state */
    while (1) {
        struct event ev = queue_pop();      /* sleeps while the queue is empty */
        const char *reason = controller_handle_event(&ctrl, &ev, &cfg);
        motor_set_target(ctrl.window == OPEN ? 90 : 0);
        leds_update(&ctrl);     /* the state may have changed: show it */

        flockfile(stdout);      /* keep the line whole: other threads print too */
        printf("%s", event_name[ev.type]);
        if (ev.type == EV_INDOOR_TEMP || ev.type == EV_OUTDOOR_TEMP)
            printf(" %.2f C", ev.value);    /* only these have a value */
        printf(" -> %s (%s)\n", ctrl.window == OPEN ? "OPEN" : "CLOSED", reason);
        funlockfile(stdout);
    }
}