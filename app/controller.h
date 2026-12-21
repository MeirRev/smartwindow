/* controller.h - window open/close decision (FR-02..FR-05) */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "config.h"

enum season { WINTER, SUMMER };
enum window { CLOSED, OPEN };

/* Returns the wanted window state. Pure logic: no hardware. */
enum window decide(enum season season, double indoor, double outdoor,
                   enum window current, const struct config *cfg);

#endif /* CONTROLLER_H */