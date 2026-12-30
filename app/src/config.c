/* config.c - read /etc/smartwindow.conf (FR-18, FR-19) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"

void load_config(const char *path, struct config *cfg)
{
    /* 1. Defaults from config.h (FR-19) */
    cfg->temp_read_s  = TEMP_READ_S;
    cfg->max_failures = MAX_FAILURES;

    cfg->rain_confirm_s  = RAIN_CONFIRM_S;
    cfg->rain_stop_s = RAIN_STOP_S;

    cfg->move_time_s = MOVE_TIME_S;
    strcpy(cfg->servo_pwm, SERVO_PWM_PATH);
    cfg->servo_closed_ns = SERVO_CLOSED_NS;
    cfg->servo_open_ns   = SERVO_OPEN_NS;
    cfg->servo_min_ns    = SERVO_MIN_NS;
    cfg->servo_max_ns    = SERVO_MAX_NS;

    cfg->winter_open_c  = WINTER_OPEN_C;
    cfg->winter_close_c = WINTER_CLOSE_C;
    cfg->summer_diff_c  = SUMMER_DIFF_C;

    strcpy(cfg->indoor_sensor, INDOOR_SENSOR_PATH);
    strcpy(cfg->outdoor_sensor, OUTDOOR_SENSOR_PATH); 
    strcpy(cfg->state_file, STATE_PATH);


    /* 2. Open the file. No file? keep the defaults */
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return;

    /* 3. Each "name = value" line overrides a default (FR-18) */
    char line[256], key[64], value[128];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%63s = %127s", key, value) != 2)
            continue;
        if (strcmp(key, "temp_read_s") == 0)    cfg->temp_read_s    = atoi(value);
        if (strcmp(key, "max_failures") == 0)   cfg->max_failures   = atoi(value);
        if (strcmp(key, "rain_confirm_s") == 0) cfg->rain_confirm_s = atoi(value);
        if (strcmp(key, "rain_stop_s") == 0)   cfg->rain_stop_s = atoi(value);
        if (strcmp(key, "move_time_s") == 0)    cfg->move_time_s = atoi(value);
        if (strcmp(key, "servo_pwm") == 0)       strcpy(cfg->servo_pwm, value);
        if (strcmp(key, "servo_closed_ns") == 0) cfg->servo_closed_ns = atoi(value);
        if (strcmp(key, "servo_open_ns") == 0)   cfg->servo_open_ns   = atoi(value);
        if (strcmp(key, "servo_min_ns") == 0)    cfg->servo_min_ns    = atoi(value);
        if (strcmp(key, "servo_max_ns") == 0)    cfg->servo_max_ns    = atoi(value);
        if (strcmp(key, "indoor_sensor") == 0)  strcpy(cfg->indoor_sensor, value);
        if (strcmp(key, "outdoor_sensor") == 0)  strcpy(cfg->outdoor_sensor, value);
        if (strcmp(key, "state_file") == 0)      strcpy(cfg->state_file, value);
        if (strcmp(key, "winter_open_c") == 0)  cfg->winter_open_c  = atof(value);
        if (strcmp(key, "winter_close_c") == 0) cfg->winter_close_c = atof(value);
        if (strcmp(key, "summer_diff_c") == 0)  cfg->summer_diff_c  = atof(value);
    }
    /* 4. The window never moves faster than 3 s (FR-13) */
    if (cfg->move_time_s < MOVE_TIME_S)
        cfg->move_time_s = MOVE_TIME_S;
    fclose(fp);
}