/* state.c - save the state to a file, and read it at startup (FR-15) */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "controller.h"

/* Same order as enum mode in controller.h */
static const char *mode_name[] = { "manual", "winter", "summer" };

/* Call after controller_init: s already has the first-start values (FR-14).
 * Only a value that is different has to be read from the file. */
void load_state(const char *path, struct ctrl_state *s)
{
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return;                 /* no file: first start */

    char line[64], key[32], value[32];
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%31s = %31s", key, value) != 2)
            continue;
        if (strcmp(key, "mode") == 0 && strcmp(value, "winter") == 0)     s->mode = WINTER;
        if (strcmp(key, "mode") == 0 && strcmp(value, "summer") == 0)     s->mode = SUMMER;
        if (strcmp(key, "close_on_rain") == 0 && strcmp(value, "0") == 0) s->close_on_rain = false;
        if (strcmp(key, "window") == 0 && strcmp(value, "open") == 0)     s->window = OPEN;
    }
    fclose(fp);
}

void save_state(const char *path, const struct ctrl_state *s)
{
    FILE *fp = fopen(path, "w");
    if (fp == NULL) { fprintf(stderr, "Cannot write %s\n", path); return; }

    fprintf(fp, "mode = %s\n", mode_name[s->mode]);
    fprintf(fp, "close_on_rain = %d\n", s->close_on_rain);
    fprintf(fp, "window = %s\n", s->window == OPEN ? "open" : "closed");

    fflush(fp);                 /* from the program to Linux */
    fsync(fileno(fp));          /* from Linux to the SD card, now */
    fclose(fp);
}