#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "queue.h"

static int read_temp(const char *sensor, double *temp)
{
    FILE *fp = fopen(sensor, "r");
    if (fp == NULL) { fprintf(stderr, "Sensor not found: check its wires and path (%s)\n", sensor); return -1; }

    /* in_temp_input has one line with one number, the temperature in
     * 1/1000 C, for example: 20660.000000000
     * If the sensor does not answer, the read fails and fgets() returns NULL. */
    char buffer[100];
    char *line = fgets(buffer, sizeof(buffer), fp);
    fclose(fp);
    if (line == NULL) { fprintf(stderr, "No answer: check the SDA and SCL wires\n"); return -1; }

    char *end;
    double milli = strtod(buffer, &end);
    if (end == buffer) { fprintf(stderr, "No number in %s: check the path in smartwindow.conf\n", sensor); return -1; }

    double t = milli / 1000.0;
    if (t < -20.0 || t > 60.0) { fprintf(stderr, "Out of range (%.2f C): check the sensor and its wires\n", t); return -1; }
    *temp = t;
    return 0;
}

void *indoor_thread(void *arg) 
{
    const struct config *cfg = arg;
    printf("Sensor: %s | every %d s | fail after %d\n",
       cfg->indoor_sensor, cfg->temp_read_s, cfg->max_failures);

    double last_valid = 0.0; int has_valid = 0; int failures = 0;
    while (1) {
        double t;
        if (read_temp(cfg->indoor_sensor, &t) == 0) {
            failures = 0; has_valid = 1; last_valid = t;
            printf("Indoor: %.2f C\n", last_valid);
            queue_push((struct event){ EV_INDOOR_TEMP, t });
        } else {
            failures++;
            if (failures >= cfg->max_failures) {
                fprintf(stderr, "Indoor sensor FAILED after %d consecutive errors\n", failures);
                queue_push((struct event){ .type = EV_INDOOR_FAILED });
                return NULL;    /* only this thread ends */
            }
            /* Not connected at boot? Connect the driver to the sensor */
            system("/etc/init.d/S36bme280.sh start");
            if (has_valid)
                printf("Indoor: %.2f C (read failed %d/%d, using last valid value)\n",
                       last_valid, failures, cfg->max_failures);
            else
                printf("Indoor: no valid reading yet (read failed %d/%d)\n",
                       failures, cfg->max_failures);
        }
        sleep(cfg->temp_read_s);
    }
}