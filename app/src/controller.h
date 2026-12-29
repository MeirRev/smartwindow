/* controller.h - the controller: gets events, decides (FR-01..FR-17).
 * Pure logic: no sensors, no motor, no LEDs, no printing.
 * Matches the state machine on slide 28 of the PDR. */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdbool.h>
#include "config.h"

enum mode   { MANUAL, WINTER, SUMMER };   /* FR-01 */
enum window { CLOSED, OPEN };

/* What can happen. Each event comes from another thread. */
enum event_type {
    EV_INDOOR_TEMP,      /* indoor sensor thread: value = degrees C   */
    EV_OUTDOOR_TEMP,     /* outdoor sensor thread: value = degrees C  */
    EV_INDOOR_FAILED,    /* indoor sensor marked failed (FR-16)       */
    EV_OUTDOOR_FAILED,   /* outdoor sensor marked failed (FR-16)      */
    EV_RAIN_CONFIRMED,   /* rain thread: wet for 5 s (FR-07)          */
    EV_RAIN_STOPPED,     /* rain thread: dry for 1 min (FR-08)        */
    EV_BTN_WINTER,       /* buttons thread (FR-11)                    */
    EV_BTN_SUMMER,
    EV_BTN_OPEN_CLOSE,
    EV_BTN_RAIN
};

struct event {
    enum event_type type;
    double value;        /* used only by the two temperature events */
};

/* Everything the controller remembers */
struct ctrl_state {
    enum mode   mode;
    enum window window;          /* where the window should be        */
    bool close_on_rain;          /* blue LED (FR-11)                  */
    bool raining;                /* last word from the rain thread    */
    double indoor, outdoor;      /* last valid temperatures           */
    bool have_indoor, have_outdoor;
    bool indoor_ok, outdoor_ok;  /* false after "sensor failed"       */
};

/* First start (FR-14): Manual, closed, close-on-rain on */
void controller_init(struct ctrl_state *s);

/* Handle one event, update s. Returns a short reason for the log. */
const char *controller_handle_event(struct ctrl_state *s,
                                    const struct event *ev,
                                    const struct config *cfg);

/* Temperature rules only (FR-02..FR-05). In MANUAL returns current.
 * Called by the controller; the tests also call it directly. */
enum window window_by_temperature(enum mode mode, double indoor,
                                  double outdoor, enum window current,
                                  const struct config *cfg);

#endif /* CONTROLLER_H */