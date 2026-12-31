/* controller.c - the controller (FR-01..FR-17). See controller.h. */
#include "controller.h"

enum window window_by_temperature(enum mode mode, double indoor,
                                  double outdoor, enum window current,
                                  const struct config *cfg)
{
    if (mode == WINTER) {
        if (outdoor >= cfg->winter_open_c)  return OPEN;    /* FR-02 */
        if (outdoor <= cfg->winter_close_c) return CLOSED;  /* FR-03 */
    } else if (mode == SUMMER) {
        if (outdoor <= indoor - cfg->summer_diff_c) return OPEN;    /* FR-04 */
        if (outdoor >= indoor + cfg->summer_diff_c) return CLOSED;  /* FR-05 */
    }
    return current;   /* MANUAL, or in between: keep (hysteresis) */
}

void controller_init(struct ctrl_state *s)
{
    *s = (struct ctrl_state){ 0 };   /* everything false / zero */
    s->mode = MANUAL;                /* FR-14 */
    s->window = CLOSED;
    s->close_on_rain = true;
    s->indoor_ok = true;
    s->outdoor_ok = true;
}

/* Where the window should be: rain first, then temperature
 * (the PDR flowchart, "no button pressed") */
static const char *window_by_rain_and_temperature(struct ctrl_state *s,
                                                  bool rain_began,
                                                  const struct config *cfg)
{
    if (s->mode == MANUAL) {
        if (rain_began && s->close_on_rain) {
            s->window = CLOSED;
            return "rain began: close (FR-10)";
        }
        return "manual: window moves only on a button";
    }
    if (s->raining && s->close_on_rain) {
        s->window = CLOSED;
        return "raining: close (FR-06)";
    }
    if (!s->have_outdoor || (s->mode == SUMMER && !s->have_indoor))
        return "waiting for temperatures";
    s->window = window_by_temperature(s->mode, s->indoor, s->outdoor,
                                      s->window, cfg);
    return "temperature rules (FR-02..FR-05)";
}

const char *controller_handle_event(struct ctrl_state *s,
                                    const struct event *ev,
                                    const struct config *cfg)
{
    switch (ev->type) {
    case EV_INDOOR_TEMP:
        s->indoor = ev->value;
        s->have_indoor = true;
        return window_by_rain_and_temperature(s, false, cfg);
    case EV_OUTDOOR_TEMP:
        s->outdoor = ev->value;
        s->have_outdoor = true;
        return window_by_rain_and_temperature(s, false, cfg);

    case EV_INDOOR_FAILED:
    case EV_OUTDOOR_FAILED:
        if (ev->type == EV_INDOOR_FAILED) s->indoor_ok = false;
        else                              s->outdoor_ok = false;
        if (s->mode != MANUAL) {
            s->mode = MANUAL;            /* window stays where it is */
            return "sensor failed: manual (FR-17)";
        }
        return "sensor failed: already manual";

    case EV_RAIN_CONFIRMED: {
        bool began = !s->raining;
        s->raining = true;
        return window_by_rain_and_temperature(s, began, cfg);
    }
    case EV_RAIN_STOPPED:
        s->raining = false;
        return window_by_rain_and_temperature(s, false, cfg);

    case EV_BTN_OPEN_CLOSE:              /* the user always wins (FR-09) */
        if (s->mode != MANUAL)           /* only when the mode changes (FR-12) */
            s->close_on_rain = true;
        s->mode = MANUAL;
        s->window = (s->window == OPEN) ? CLOSED : OPEN;
        return "open/close button: manual, window toggled (FR-11)";
    case EV_BTN_WINTER:
    case EV_BTN_SUMMER: {
        if (!s->indoor_ok || !s->outdoor_ok)
            return "mode button ignored: a sensor failed (FR-17)";
        enum mode new_mode = (ev->type == EV_BTN_WINTER) ? WINTER : SUMMER;
        if (s->mode != new_mode)         /* only when the mode changes (FR-12) */
            s->close_on_rain = true;
        s->mode = new_mode;
        return window_by_rain_and_temperature(s, false, cfg);
    }
    case EV_BTN_RAIN:
        s->close_on_rain = !s->close_on_rain;   /* FR-11 */
        /* Turned on while it rains: close now, also in manual */
        return window_by_rain_and_temperature(s, s->raining, cfg);
    }
    return "unknown event";
}