/* main.c - Smart Window (slide 26 of the PDR). Two processes:
 *   the guard   - main(). Starts the service, and starts it again if it stops
 *   the service - run_smartwindow(). The threads and the controller
 * Usage: smartwindow [manual|winter|summer] [config_file] */
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <sys/wait.h>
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

/* The saved state, from state.c */
void load_state(const char *path, struct ctrl_state *s);
void save_state(const char *path, const struct ctrl_state *s);

/* For printing. Same order as enum event_type in controller.h */
static const char *event_name[] = {
    "EV_INDOOR_TEMP", "EV_OUTDOOR_TEMP", "EV_INDOOR_FAILED",
    "EV_OUTDOOR_FAILED", "EV_RAIN_CONFIRMED", "EV_RAIN_STOPPED",
    "EV_BTN_WINTER", "EV_BTN_SUMMER", "EV_BTN_OPEN_CLOSE", "EV_BTN_RAIN"
};

/* The service: runs forever. Returns only if it could not start */
static int run_smartwindow(const char *mode, const char *config_path)
{
    /* 1. Read the settings once. All the threads share them */
    struct config cfg;
    load_config(config_path, &cfg);

    /* 2. Start from the saved state. No file: manual, closed (FR-14, FR-15) */
    struct ctrl_state ctrl;
    controller_init(&ctrl);
    load_state(cfg.state_file, &ctrl);
    motor_set_target(ctrl.window == OPEN ? 90 : 0);     /* before the motor thread starts */

    /* 3. The word plays a button press. "manual" presses nothing */
    if (strcmp(mode, "winter") == 0)
        queue_push((struct event){ .type = EV_BTN_WINTER });
    else if (strcmp(mode, "summer") == 0)
        queue_push((struct event){ .type = EV_BTN_SUMMER });

    /* 4. Start the sensors, the motor and the buttons */
    pthread_t indoor, outdoor, rain, motor , buttons;
    if (pthread_create(&indoor,  NULL, indoor_thread,  &cfg) != 0 ||
        pthread_create(&outdoor, NULL, outdoor_thread, &cfg) != 0 ||
        pthread_create(&rain,    NULL, rain_thread,    &cfg) != 0 ||
        pthread_create(&motor,   NULL, motor_thread,   &cfg) != 0||
        pthread_create(&buttons,   NULL, buttons_thread,   &cfg) != 0) {
        fprintf(stderr, "Cannot start the threads\n");
        return 1;
    }

    /* 5. The controller: one event at a time, forever */
    leds_init();                /* prepare the LED pins, all off */
    leds_update(&ctrl);         /* turn on the LEDs of the starting state */
    while (1) {
        struct event ev = queue_pop();      /* sleeps while the queue is empty */
        struct ctrl_state old = ctrl;       /* to see what the event changed */
        const char *reason = controller_handle_event(&ctrl, &ev, &cfg);
        motor_set_target(ctrl.window == OPEN ? 90 : 0);
        leds_update(&ctrl);     /* the state may have changed: show it */

        bool changed = ctrl.mode != old.mode ||
                       ctrl.close_on_rain != old.close_on_rain ||
                       ctrl.window != old.window;
        if (changed)
            save_state(cfg.state_file, &ctrl);

        /* A temperature that changed nothing is not printed */
        bool is_temp = ev.type == EV_INDOOR_TEMP || ev.type == EV_OUTDOOR_TEMP;
        if (is_temp && !changed)
            continue;

        flockfile(stdout);      /* keep the line whole: other threads print too */
        printf("%s", event_name[ev.type]);
        if (is_temp)
            printf(" %.2f C", ev.value);    /* only these have a value */
        printf(" -> %s (%s)\n", ctrl.window == OPEN ? "OPEN" : "CLOSED", reason);
        funlockfile(stdout);
    }
}

/* The guard: does almost nothing, so there is almost nothing in it to fail */
int main(int argc, char *argv[])
{
    const char *mode        = (argc >= 2) ? argv[1] : "manual";
    const char *config_path = (argc >= 3) ? argv[2] : CONFIG_PATH;

    if (strcmp(mode, "manual") != 0 && strcmp(mode, "winter") != 0 && strcmp(mode, "summer") != 0) {
        fprintf(stderr, "Usage: %s [manual|winter|summer] [config_file]\n", argv[0]);
        return 1;
    }

    /* Write every line at once, also when the output goes to a log file */
    setvbuf(stdout, NULL, _IOLBF, 0);

    while (1) {
        pid_t pid = fork();             /* from here there are two processes */
        if (pid < 0) { perror("fork"); return 1; }
        if (pid == 0) {                 /* the new one: the service */
            prctl(PR_SET_PDEATHSIG, SIGTERM);   /* the guard ended? end too */
            return run_smartwindow(mode, config_path);
        }

        waitpid(pid, NULL, 0);          /* the guard sleeps until the service ends */
        fprintf(stderr, "Guard: the service stopped, starting it again\n");
        mode = "manual";                /* no button press: continue from the saved state */
        sleep(1);                       /* if it fails every time, do not run nonstop */
    }
}