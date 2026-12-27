/* test_queue.c - tests for the event queue (queue.c)
 * Runs on the VM, no hardware.
 * Returns 0 if all passed, 1 otherwise (so make test sees a failure). */
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include "queue.h"

static int failed = 0;

static void check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failed++;
}

/* Push n temperatures: 0, 1, 2 ... */
static void push_numbers(int n)
{
    for (int i = 0; i < n; i++)
        queue_push((struct event){ EV_INDOOR_TEMP, i });
}

/* Pop n events. Returns 1 if they came out as 0, 1, 2 ... */
static int pop_numbers(int n)
{
    int ok = 1;
    for (int i = 0; i < n; i++)
        if (queue_pop().value != i) ok = 0;
    return ok;
}

/* A thread like the rain sensor: sends one event after 1 s */
static void *late_rain(void *arg)
{
    (void)arg;
    sleep(1);
    queue_push((struct event){ .type = EV_RAIN_CONFIRMED });
    return NULL;
}

/* A thread like a busy sensor: sends 16 events at once */
static void *busy_sensor(void *arg)
{
    (void)arg;
    push_numbers(16);
    return NULL;
}

int main(void)
{
    /* 1. First in, first out */
    push_numbers(3);
    check("first in, first out", pop_numbers(3));

    /* 2. 5 rounds of 20 = 100 events: goes around the ring of 32 */
    int ok = 1;
    for (int round = 0; round < 5; round++) {
        push_numbers(20);
        if (!pop_numbers(20)) ok = 0;
    }
    check("the order is kept around the ring", ok);

    /* 3. 33 events, only 32 places: the last one is lost */
    push_numbers(33);
    ok = pop_numbers(32);
    queue_push((struct event){ EV_OUTDOOR_TEMP, 99 });
    check("full queue: the first 32 are kept", ok && queue_pop().value == 99);

    /* 4. Empty queue: pop must sleep until the event comes, 1 s later */
    pthread_t rain;
    time_t start = time(NULL);
    pthread_create(&rain, NULL, late_rain, NULL);
    struct event ev = queue_pop();
    check("empty queue: pop waits for the event",
          ev.type == EV_RAIN_CONFIRMED && time(NULL) - start >= 1);
    pthread_join(rain, NULL);

    /* 5. Two threads push together, 2000 times: the mutex must keep all.
     *    Each sends 0..15, so every round must add up to 2 * 120 = 240.
     *    If an event was lost, pop sleeps forever: test_queue.sh stops it */
    ok = 1;
    for (int round = 0; round < 2000; round++) {
        pthread_t a, b;
        pthread_create(&a, NULL, busy_sensor, NULL);
        pthread_create(&b, NULL, busy_sensor, NULL);
        double sum = 0;
        for (int i = 0; i < 32; i++)
            sum += queue_pop().value;
        pthread_join(a, NULL);
        pthread_join(b, NULL);
        if (sum != 240) ok = 0;
    }
    check("two threads together: no event is lost", ok);

    printf("%d/5 passed\n", 5 - failed);
    return failed ? 1 : 0;
}