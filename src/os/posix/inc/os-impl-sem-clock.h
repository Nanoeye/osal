/* Linux clock conversion for the three semaphore implementations. */
#ifndef OS_IMPL_SEM_CLOCK_H
#define OS_IMPL_SEM_CLOCK_H

#include "osapi-clock.h"
#include <time.h>

static inline clockid_t OS_Posix_SemClock(OS_clock_type_t type)
{
    return type == OS_CLOCK_MONOTONIC ? CLOCK_MONOTONIC : CLOCK_REALTIME;
}

static inline struct timespec OS_Posix_SemDeadline(OS_time_t deadline)
{
    struct timespec ts = {0, 0};

    /* Negative deadlines have expired. Still let the native call try immediately. */
    if (OS_TimeGetSign(deadline) >= 0)
    {
        ts.tv_sec  = OS_TimeGetTotalSeconds(deadline);
        ts.tv_nsec = OS_TimeGetNanosecondsPart(deadline);
    }
    return ts;
}

#endif
