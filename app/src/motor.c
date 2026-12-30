/* motor.c - the motor thread: moves the window with a servo (PDR FR-13).
 * The servo gets its angle from the length of a PWM pulse, through sysfs. */
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include "config.h"

#define OPEN_ANGLE  90
#define PERIOD_NS   20000000    /* one pulse every 20 ms */


/* Shared by the controller and the motor thread. The lock protects target */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  new_target = PTHREAD_COND_INITIALIZER;
static int target = 0;          /* where the window should be */

static int range;               /* pulse difference, closed to open. Set by motor_init */

/* Write one number to a sysfs file, like: echo value > path */
static int write_number(const char *path, int value)
{
    FILE *fp = fopen(path, "w");
    if (fp == NULL) { fprintf(stderr, "Cannot open %s\n", path); return -1; }

    fprintf(fp, "%d", value);

    /* The number is really sent here, so a refusal shows up here */
    if (fclose(fp) != 0) { fprintf(stderr, "%s refused %d\n", path, value); return -1; }
    return 0;
}

/* Turn the servo to angle: 0 = closed, 90 = open */
static int set_angle(const struct config *cfg, int angle)
{
    char path[160];
    snprintf(path, sizeof(path), "%s/pwm2/duty_cycle", cfg->servo_pwm);

    /* Start from closed and add the part of the way we need.
     * Multiply before dividing: in C, 45 / 90 is 0 and not 0.5 */
    int pulse = cfg->servo_closed_ns + (range * angle) / OPEN_ANGLE;
    return write_number(path, pulse);
}

/* Prepare the PWM and send the window to angle. Returns 0 if OK */
static int motor_init(const struct config *cfg, int angle)
{
    char path[160];
    
    int closed = cfg->servo_closed_ns, open = cfg->servo_open_ns;
    int min  = cfg->servo_min_ns, max  = cfg->servo_max_ns;
    range = open - closed;
    /* A wrong number in the config file could push the servo past its end */
    if (closed < min || closed > max || open < min || open > max) {
        fprintf(stderr, "Servo pulse out of range: check smartwindow.conf\n");
        return -1;
    }
    /* 1. Ask for channel 2, unless it is still open from the last run */
    snprintf(path, sizeof(path), "%s/pwm2", cfg->servo_pwm);
    if (access(path, F_OK) != 0) {
        snprintf(path, sizeof(path), "%s/export", cfg->servo_pwm);
        if (write_number(path, 2) != 0)
            return -1;
    }

    /* 2. One pulse every 20 ms */
    snprintf(path, sizeof(path), "%s/pwm2/period", cfg->servo_pwm);
    if (write_number(path, PERIOD_NS) != 0)
        return -1;

    /* 3. First position: where the window was last time (FR-15) */
    if (set_angle(cfg, angle) != 0)
        return -1;

    /* 4. Last step: turn the pulses on */
    snprintf(path, sizeof(path), "%s/pwm2/enable", cfg->servo_pwm);
    return write_number(path, 1);
}

void *motor_thread(void *arg)
{
    const struct config *cfg = arg;
    /* main() already set the target from the saved state */
    pthread_mutex_lock(&lock);
    int angle = target;         /* where the window is now */
    pthread_mutex_unlock(&lock);

    if (motor_init(cfg, angle) != 0) {
        fprintf(stderr, "Motor is not working: check the PWM\n");
        return NULL;
    }

    /* 90 steps have 89 waits between them. +1 rounds up: never under 3 s */
    int step_us = cfg->move_time_s * 1000000 / (OPEN_ANGLE - 1) + 1;

    while (1) {
        /* Sleep while the window is already where it should be */
        pthread_mutex_lock(&lock);
        while (angle == target)
            pthread_cond_wait(&new_target, &lock);
        int goal = target;
        pthread_mutex_unlock(&lock);

        /* One degree closer. Then look at the target again, so a new
         * target (rain!) turns the window back in the middle of a move */
        angle += (goal > angle) ? 1 : -1;
        set_angle(cfg, angle);
        usleep(step_us);
        if (angle == goal)
            printf("Motor: at %d degrees\n", angle);
    }
}

/* The controller calls this: where should the window be?
 * 0 = closed, 90 = open. Only leaves the target for the motor thread,
 * so it returns at once and does not wait for the movement. */
void motor_set_target(int angle)
{
    pthread_mutex_lock(&lock);
    if (angle != target) {
        target = angle;
        pthread_cond_signal(&new_target);   /* wake the motor, if it sleeps */
    }
    pthread_mutex_unlock(&lock);
}