#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "config.h"

int read_temp(const char *sensor, double *temp)
{
    FILE *fp = fopen(sensor, "r");
    if (fp == NULL) { perror(sensor); return -1; }
    char buffer[100];
    char *line = fgets(buffer, sizeof(buffer), fp);
    fclose(fp);
    if (line == NULL) { fprintf(stderr, "Cannot read from %s\n", sensor); return -1; }
    char *end;
    double milli = strtod(buffer, &end);
    if (end == buffer) { fprintf(stderr, "Corrupted data in %s\n", sensor); return -1; }
    double t = milli / 1000.0;
    if (t < -20.0 || t > 60.0) { fprintf(stderr, "Temperature out of range: %.2f C\n", t); return -1; }
    *temp = t;
    return 0;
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
    printf("Sensor: %s | every %d s | fail after %d\n",
           cfg.outdoor_sensor, cfg.temp_read_s, cfg.max_failures);

    double last_valid = 0.0; int has_valid = 0; int failures = 0;
    while (1) {
        double t;
        if (read_temp(cfg.outdoor_sensor, &t) == 0) {
            failures = 0; has_valid = 1; last_valid = t;
            printf("Outdoor: %.2f C\n", last_valid);
        } else {
            failures++;
            if (failures >= cfg.max_failures) {
                fprintf(stderr, "Outdoor sensor FAILED after %d consecutive errors\n", failures);
                return 1;
            }
            if (has_valid)
                printf("Outdoor: %.2f C (read failed %d/%d, using last valid value)\n",
                       last_valid, failures, cfg.max_failures);
            else
                printf("Outdoor: no valid reading yet (read failed %d/%d)\n",
                       failures, cfg.max_failures);
        }
        sleep(cfg.temp_read_s);
    }
}