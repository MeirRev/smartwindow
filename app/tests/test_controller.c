/* test_controller.c - checks decide() against a table of cases */
#include <stdio.h>
#include "controller.h"

struct tcase {
    const char *name;
    enum season season;
    double indoor, outdoor;
    enum window current, expected;
};

static const struct tcase cases[] = {
    /* name                          season  in    out    current  expected */
    {"winter warm -> open",          WINTER, 22,   20,    CLOSED,  OPEN},
    {"winter exactly 19 -> open",    WINTER, 22,   19,    CLOSED,  OPEN},
    {"winter cold -> close",         WINTER, 22,   15,    OPEN,    CLOSED},
    {"winter exactly 17 -> close",   WINTER, 22,   17,    OPEN,    CLOSED},
    {"winter middle stays open",     WINTER, 22,   18,    OPEN,    OPEN},
    {"winter middle stays closed",   WINTER, 22,   18,    CLOSED,  CLOSED},
    {"winter 18.99 no rounding",     WINTER, 22,   18.99, CLOSED,  CLOSED},
    {"winter 17.01 no rounding",     WINTER, 22,   17.01, OPEN,    OPEN},
    {"summer cooler out -> open",    SUMMER, 25,   22,    CLOSED,  OPEN},
    {"summer exactly in-2 -> open",  SUMMER, 25,   23,    CLOSED,  OPEN},
    {"summer hotter out -> close",   SUMMER, 25,   28,    OPEN,    CLOSED},
    {"summer exactly in+2 -> close", SUMMER, 25,   27,    OPEN,    CLOSED},
    {"summer middle stays open",     SUMMER, 25,   24,    OPEN,    OPEN},
    {"summer middle stays closed",   SUMMER, 25,   26,    CLOSED,  CLOSED},
};

int main(void)
{
    /* Test's own values, independent of config.h:
     * the table above is built around them. */
    struct config cfg = { .winter_open_c = 19, .winter_close_c = 17,
                          .summer_diff_c = 2 };
    int n = sizeof cases / sizeof cases[0];
    int failed = 0;

    for (int i = 0; i < n; i++) {
        const struct tcase *t = &cases[i];
        enum window got = decide(t->season, t->indoor, t->outdoor,
                                 t->current, &cfg);
        if (got == t->expected) {
            printf("PASS: %s\n", t->name);
        } else {
            printf("FAIL: %s (got %d, expected %d)\n",
                   t->name, got, t->expected);
            failed++;
        }
    }
    printf("%d/%d passed\n", n - failed, n);
    return failed ? 1 : 0;
}