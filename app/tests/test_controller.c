/* test_controller.c - tests for the controller (controller.c)
 *
 * Runs on the VM, no hardware. Two parts, each a table + a loop:
 *
 *  Part 1  temp_cases[]      window_by_temperature() alone.
 *          One row = one question: mode, temperatures, window now
 *          -> where the window should be (FR-02..FR-05).
 *
 *  Part 2  scenario_steps[]  the whole controller, event by event.
 *          Rows are short stories: each row sends one event to
 *          controller_handle_event() and checks the state after it.
 *          The state is kept from row to row; new_scenario = true
 *          starts a story again from controller_init() (FR-14).
 *
 * Prints PASS/FAIL per row and "N/N passed".
 * Returns 0 if all passed, 1 otherwise (so make test sees a failure).
 */
#include <stdio.h>
#include "controller.h"

/* ---------- Part 1: temperature rules only ----------
 *
 * Tests one function: window_by_temperature(). It is like a calculator:
 * it gets temperatures and answers OPEN or CLOSED. It remembers nothing,
 * so every row stands on its own and the order does not matter.
 *
 * Example: {"summer exactly in-2 -> open", SUMMER, 25, 23, CLOSED, OPEN}
 *   Summer, 25 inside, 23 outside, window closed -> it should open. */
struct temp_case {
    const char *name;        /* printed next to PASS / FAIL             */
    enum mode mode;          /* given: WINTER or SUMMER                 */
    double indoor, outdoor;  /* given: temperatures, degrees C          */
    enum window current;     /* given: where the window is now          */
    enum window expected;    /* the right answer                        */
};

static const struct temp_case temp_cases[] = {
    /* name                          mode    in    out    current  expected */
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

/* ---------- Part 2: the whole controller, event by event ----------
 *
 * Tests controller_handle_event(): buttons, rain, temperatures, failures.
 * The controller remembers (mode, window, last temperatures, rain), so
 * the rows are a story: each row continues from the row above it, and
 * the order matters.
 *
 * Example: {"winter: 17 -> close", false, EV_OUTDOOR_TEMP, 17,
 *           WINTER, CLOSED, true}
 *   Continue the story; the outdoor sensor reports 17 -> expect Winter,
 *   window closed, close-on-rain still on. */
struct scenario_step {
    const char *name;        /* printed next to PASS / FAIL             */
    bool new_scenario;       /* true: start again from controller_init  */
    enum event_type event;   /* what happened                           */
    double value;            /* degrees C, only for temperature events  */
    enum mode mode;          /* expected after the event:               */
    enum window window;      /*   mode, window and close-on-rain        */
    bool close_on_rain;
};

/* Four stories: Manual, Winter, Summer, sensor failure.
 * Read each story from top to bottom: every row starts where the
 * row above left the controller. */
static const struct scenario_step scenario_steps[] = {
    /* name                                 new    event          value  mode    window  rain-on */
    /* Manual (FR-10, FR-11, FR-14) */
    {"start: indoor 22, no move",           true,  EV_INDOOR_TEMP,    22, MANUAL, CLOSED, true},
    {"manual ignores temperature",          false, EV_OUTDOOR_TEMP,   25, MANUAL, CLOSED, true},
    {"open/close opens",                    false, EV_BTN_OPEN_CLOSE,  0, MANUAL, OPEN,   true},
    {"manual: rain began -> close",         false, EV_RAIN_CONFIRMED,  0, MANUAL, CLOSED, true},
    {"manual: user opens during rain",      false, EV_BTN_OPEN_CLOSE,  0, MANUAL, OPEN,   true},
    {"manual: rain goes on, stays open",    false, EV_RAIN_CONFIRMED,  0, MANUAL, OPEN,   true},
    {"manual: rain stopped, no move",       false, EV_RAIN_STOPPED,    0, MANUAL, OPEN,   true},
    {"manual: rain button, setting off",    false, EV_BTN_RAIN,        0, MANUAL, OPEN,   false},
    {"manual: rain began, stays open",      false, EV_RAIN_CONFIRMED,  0, MANUAL, OPEN,   false},
    {"manual: rain button on in rain, close",false, EV_BTN_RAIN,       0, MANUAL, CLOSED, true},
    {"manual: rain button off again",       false, EV_BTN_RAIN,        0, MANUAL, CLOSED, false},
    {"open/close again: still off (FR-12)", false, EV_BTN_OPEN_CLOSE,  0, MANUAL, OPEN,   false},
    /* Winter (FR-02, FR-03, FR-06, FR-12) */
    {"winter: outdoor 20 known",            true,  EV_OUTDOOR_TEMP,   20, MANUAL, CLOSED, true},
    {"winter button: 20 -> open",           false, EV_BTN_WINTER,      0, WINTER, OPEN,   true},
    {"winter: 18 stays open",               false, EV_OUTDOOR_TEMP,   18, WINTER, OPEN,   true},
    {"winter: 17 -> close",                 false, EV_OUTDOOR_TEMP,   17, WINTER, CLOSED, true},
    {"winter: 20 -> open",                  false, EV_OUTDOOR_TEMP,   20, WINTER, OPEN,   true},
    {"winter: rain -> close",               false, EV_RAIN_CONFIRMED,  0, WINTER, CLOSED, true},
    {"winter: warm but raining, closed",    false, EV_OUTDOOR_TEMP,   25, WINTER, CLOSED, true},
    {"winter: rain button off -> open",     false, EV_BTN_RAIN,        0, WINTER, OPEN,   false},
    {"winter: rain button on -> close",     false, EV_BTN_RAIN,        0, WINTER, CLOSED, true},
    {"winter: rain stopped -> open",        false, EV_RAIN_STOPPED,    0, WINTER, OPEN,   true},
    {"winter: rain button off",             false, EV_BTN_RAIN,        0, WINTER, OPEN,   false},
    {"winter button again: still off (FR-12)",false, EV_BTN_WINTER,    0, WINTER, OPEN,   false},
    {"winter to manual: setting on (FR-12)",false, EV_BTN_OPEN_CLOSE,  0, MANUAL, CLOSED, true},
    /* Summer (FR-04, FR-05) */
    {"summer: indoor 22",                   true,  EV_INDOOR_TEMP,    22, MANUAL, CLOSED, true},
    {"summer: outdoor 25",                  false, EV_OUTDOOR_TEMP,   25, MANUAL, CLOSED, true},
    {"summer button: 25 vs 22 -> closed",   false, EV_BTN_SUMMER,      0, SUMMER, CLOSED, true},
    {"summer: 19 vs 22 -> open",            false, EV_OUTDOOR_TEMP,   19, SUMMER, OPEN,   true},
    {"summer: 21 vs 22 stays open",         false, EV_OUTDOOR_TEMP,   21, SUMMER, OPEN,   true},
    {"summer: 24 vs 22 -> close",           false, EV_OUTDOOR_TEMP,   24, SUMMER, CLOSED, true},
    /* Sensor failure (FR-17) */
    {"summer: 19 vs 22 -> open again",      false, EV_OUTDOOR_TEMP,   19, SUMMER, OPEN,   true},
    {"outdoor failed -> manual, stays open",false, EV_OUTDOOR_FAILED,  0, MANUAL, OPEN,   true},
    {"winter button ignored after failure", false, EV_BTN_WINTER,      0, MANUAL, OPEN,   true},
    {"open/close still works",              false, EV_BTN_OPEN_CLOSE,  0, MANUAL, CLOSED, true},
};

int main(void)
{
    /* Test's own values, independent of config.h:
     * the table above is built around them. */
    struct config cfg = { .winter_open_c = 19, .winter_close_c = 17,
                          .summer_diff_c = 2 };
    /* Part 1: ask window_by_temperature() each question */
    int n = sizeof temp_cases / sizeof temp_cases[0];
    int failed = 0;

    for (int i = 0; i < n; i++) {
        const struct temp_case *t = &temp_cases[i];
        enum window got = window_by_temperature(t->mode, t->indoor,
                                                t->outdoor, t->current, &cfg);
        if (got == t->expected) {
            printf("PASS: %s\n", t->name);
        } else {
            printf("FAIL: %s (got %d, expected %d)\n",
                   t->name, got, t->expected);
            failed++;
        }
    }

    /* Part 2: send the events one by one. ctrl is the controller's
     * memory; it is NOT reset between rows, only on new_scenario. */
    struct ctrl_state ctrl;
    int m = sizeof scenario_steps / sizeof scenario_steps[0];
    for (int i = 0; i < m; i++) {
        const struct scenario_step *t = &scenario_steps[i];
        if (t->new_scenario)
            controller_init(&ctrl);
        struct event ev = { t->event, t->value };
        const char *reason = controller_handle_event(&ctrl, &ev, &cfg);
        if (ctrl.mode == t->mode && ctrl.window == t->window &&
            ctrl.close_on_rain == t->close_on_rain) {
            printf("PASS: %s\n", t->name);
        } else {
            printf("FAIL: %s (got mode %d window %d rain-on %d: %s)\n",
                   t->name, ctrl.mode, ctrl.window, ctrl.close_on_rain,
                   reason);
            failed++;
        }
    }
    n += m;
    printf("%d/%d passed\n", n - failed, n);
    return failed ? 1 : 0;
}