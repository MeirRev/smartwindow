/* queue.h - the event queue (FIFO), slide 24 of the PDR.
 * The sensor threads push events, the controller pops them. */
#ifndef QUEUE_H
#define QUEUE_H

#include "controller.h"    /* struct event */

/* Add one event at the end of the queue, and wake the controller */
void queue_push(struct event ev);

/* Take the oldest event. If the queue is empty: sleep until one arrives */
struct event queue_pop(void);

#endif /* QUEUE_H */