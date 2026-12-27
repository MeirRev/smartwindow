/* queue.c - the event queue (FIFO). See queue.h. */
#include <stdio.h>
#include <pthread.h>
#include "queue.h"

#define QUEUE_SIZE 32

/* The queue is a ring: after the last place comes place 0 again */
static struct event events[QUEUE_SIZE];
static int first = 0;      /* place of the oldest event    */
static int count = 0;      /* how many events are waiting  */

/* The key: only its holder may touch the queue */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
/* The bell: rings when an event arrives */
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

void queue_push(struct event ev)
{
    pthread_mutex_lock(&lock);                      /* take the key  */

    if (count < QUEUE_SIZE) {
        events[(first + count) % QUEUE_SIZE] = ev;  /* first free place */
        count++;
        pthread_cond_signal(&not_empty);            /* ring the bell */
    } else {
        fprintf(stderr, "Queue is full: event %d lost\n", ev.type);
    }

    pthread_mutex_unlock(&lock);                    /* return the key */
}

struct event queue_pop(void)
{
    pthread_mutex_lock(&lock);                  /* take the key */

    while (count == 0)
        pthread_cond_wait(&not_empty, &lock);   /* sleep until the bell */

    struct event ev = events[first];            /* the oldest event */
    first = (first + 1) % QUEUE_SIZE;           /* the next one is now the oldest */
    count--;

    pthread_mutex_unlock(&lock);                /* return the key */
    return ev;
}