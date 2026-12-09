/* Monotonic time and short sleeps. */
#ifndef IOGW_PLATFORM_TIMING_H
#define IOGW_PLATFORM_TIMING_H

#include <time.h>

static inline long long now_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1'000'000'000LL + ts.tv_nsec;
}

static inline long long now_ms(void)
{
    return now_ns() / 1'000'000;
}

static inline void sleep_us(long us)
{
    struct timespec ts = {.tv_sec = us / 1'000'000, .tv_nsec = (us % 1'000'000) * 1000};

    nanosleep(&ts, NULL);
}

#endif
