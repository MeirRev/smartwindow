#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>     

#define READ_PERIOD_S  5
#define MAX_FAILURES   3


int read_temp(const char *sensor, double *temp)        /* <<< int: success (0) or failure (-1) */
{
    FILE *fp = fopen(sensor, "r");                      /* <<< moved here from main */
    if (fp == NULL) {
        perror(sensor);
        return -1;
    }

    char buffer[100];
    char *line = fgets(buffer, sizeof(buffer), fp);
    fclose(fp);                                         /* <<< closed once, right after reading */
    if (line == NULL) {
        fprintf(stderr, "Cannot read from %s\n", sensor);
        return -1;
    }

    char *end;
    double milli = strtod(buffer, &end);
    if (end == buffer) {
        fprintf(stderr, "Corrupted data in %s\n", sensor);
        return -1;
    }

    double t = milli / 1000.0;                          /* <<< local name 't', not 'temp' */
    if (t < -20.0 || t > 60.0) {
        fprintf(stderr, "Temperature out of range: %.2f C\n", t);   /* <<< stderr */
        return -1;
    }

    *temp = t;                                          /* <<< write the result for the caller */
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <sensor_path>\n", argv[0]);
        return 1;
    }

    double last_valid = 0.0;   /* the last good reading */
    int has_valid = 0;         /* did we ever get a good reading? */
    int failures = 0;          /* consecutive failures */

    while (1) {
        double t;

        if (read_temp(argv[1], &t) == 0) {

            failures = 0;
            has_valid =1;
            last_valid = t;
            printf("Indoor: %.2f C\n", last_valid);

        } else {
            
            failures++;
            
            if (failures == MAX_FAILURES) {
                fprintf(stderr, "Indoor sensor FAILED after %d consecutive errors\n", failures);
                return 1;
            }

            if (has_valid)
                printf("Indoor: %.2f C (read failed %d/%d, using last valid value)\n",
                       last_valid, failures, MAX_FAILURES);
            else
                printf("Indoor: no valid reading yet (read failed %d/%d)\n",
                       failures, MAX_FAILURES);
        }

        sleep(READ_PERIOD_S);
    }
}