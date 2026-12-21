/* controller.c - window open/close decision (FR-02..FR-05) */
#include "controller.h"

enum window decide(enum season season, double indoor, double outdoor,
                   enum window current, const struct config *cfg)
{
    if (season == WINTER) {
        if (outdoor >= cfg->winter_open_c)  return OPEN;
        if (outdoor <= cfg->winter_close_c) return CLOSED;
    } else { /* SUMMER */
        if (outdoor <= indoor - cfg->summer_diff_c) return OPEN;
        if (outdoor >= indoor + cfg->summer_diff_c) return CLOSED;
    }
    return current;   /* in between: keep current state (hysteresis) */
}