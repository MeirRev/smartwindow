#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "config.h"

int read_temp(const char *sensor, double *temp)
{
    FILE *fp = fopen(sensor, "r");
    if (fp == NULL) { fprintf(stderr, "Sensor not found: check its ID and wires (%s)\n", sensor); return -1; }

    /* w1_slave always has two lines, for example:
     *   00 01 7f 80 7f ff 10 10 db : crc=db YES    <- the 9 bytes the sensor sent
     *   00 01 7f 80 7f ff 10 10 db t=16000         <- the temperature, in 1/1000 C
     * Each fgets() reads the next line, or returns NULL if there is none. */
    char bytes_line[100] = "", temp_line[100] = "";
    char *got_bytes = fgets(bytes_line, sizeof(bytes_line), fp);
    char *got_temp  = fgets(temp_line, sizeof(temp_line), fp);
    fclose(fp);
    if (got_bytes == NULL || got_temp == NULL) { fprintf(stderr, "No answer: check the data and GND wires\n"); return -1; }

    /* Byte 5 is the sensor's settings, and is never 00 in a real answer
     * (DS18B20 datasheet p.8). 00 means the sensor did not really answer, for
     * example when its power wire is disconnected. Without this check an
     * answer of all zeros looks like a real 0 C, because its CRC is also valid.
     * Each byte takes 3 characters ("00 "), so byte 5 starts at 4 * 3 = 12. */
    if (strncmp(bytes_line + 12, "00", 2) == 0) { fprintf(stderr, "Settings byte is 00: check the 3.3V wire\n"); return -1; }

    /* Find "t=" and read the number after it */
    double milli;
    char *t_text = strstr(temp_line, "t=");
    if (t_text == NULL || sscanf(t_text, "t=%lf", &milli) != 1) { fprintf(stderr, "No t= in %s: check the path in smartwindow.conf\n", sensor); return -1; }

    double t = milli / 1000.0;
    if (t < -20.0 || t > 60.0) { fprintf(stderr, "Out of range (%.2f C): check the 3.3V wire\n", t); return -1; }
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