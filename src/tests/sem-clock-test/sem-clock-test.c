/* Linux integration tests for clock-selectable waits and contention. */
#include "osapi.h"
#include "utassert.h"
#include "uttest.h"
#include "utbsp.h"
#include <pthread.h>
#include <string.h>

#define CHECK(call, expected) UtAssert_INT32_EQ((call), (expected))

static osal_id_t mutex;
static osal_id_t bin;
static osal_id_t count;

static OS_time_t Deadline(OS_clock_type_t clock_type, int32 delay_ms)
{
    OS_time_t now = OS_TIME_ZERO;
    int32 rc = clock_type == OS_CLOCK_MONOTONIC ? OS_GetMonotonicTime(&now) : OS_GetLocalTime(&now);
    CHECK(rc, OS_SUCCESS);
    return OS_TimeAdd(now, OS_TimeFromTotalMilliseconds(delay_ms));
}

static void *Contender(void *arg)
{
    int32 *results = arg;
    OS_time_t now;
    results[0] = OS_MutSemTryTake(mutex);
    results[1] = OS_MutSemTimedWait(mutex, 5);
    OS_GetMonotonicTime(&now);
    now = OS_TimeAdd(now, OS_TimeFromTotalMilliseconds(5));
    results[2] = OS_MutSemTimedWaitUntil(mutex, OS_CLOCK_MONOTONIC, &now);
    OS_GetLocalTime(&now);
    now = OS_TimeAdd(now, OS_TimeFromTotalMilliseconds(5));
    results[3] = OS_MutSemTimedWaitUntil(mutex, OS_CLOCK_REALTIME, &now);
    results[4] = OS_BinSemGive(bin);
    results[5] = OS_CountSemGive(count);
    return NULL;
}

static void TestClockWait(void)
{
    OS_clock_type_t clocks[] = {OS_CLOCK_MONOTONIC, OS_CLOCK_REALTIME};
    OS_time_t deadline;
    OS_count_sem_prop_t info;
    pthread_t thread;
    int32 results[6] = {0};
    int rc;

    os_err_name_t error_name;
    CHECK(OS_GetErrorName(OS_SEM_WOULD_BLOCK, &error_name), OS_SUCCESS);
    CHECK(strcmp(error_name, "OS_SEM_WOULD_BLOCK"), 0);
    CHECK(OS_BinSemCreate(&bin, "clock_bin", OS_SEM_EMPTY, 0), OS_SUCCESS);
    CHECK(OS_CountSemCreate(&count, "clock_cnt", 0, 0), OS_SUCCESS);
    CHECK(OS_MutSemCreate(&mutex, "clock_mut", 2), OS_ERR_INVALID_ARGUMENT);
    CHECK(OS_MutSemCreate(&mutex, "clock_mut", OS_MUTSEM_OPT_DEFAULT), OS_SUCCESS);
    CHECK(OS_MutSemTake(mutex), OS_SUCCESS);
    CHECK(OS_MutSemTryTake(mutex), OS_SUCCESS);
    CHECK(OS_MutSemGive(mutex), OS_SUCCESS);
    CHECK(OS_MutSemGive(mutex), OS_SUCCESS);
    CHECK(OS_MutSemDelete(mutex), OS_SUCCESS);
    CHECK(OS_MutSemCreate(&mutex, "clock_mut", OS_MUTSEM_OPT_NON_RECURSIVE), OS_SUCCESS);
    for (unsigned i = 0; i < 2; ++i)
    {
        deadline = Deadline(clocks[i], 5);
        CHECK(OS_BinSemTimedWaitUntil(bin, clocks[i], &deadline), OS_SEM_TIMEOUT);
        deadline = Deadline(clocks[i], 5);
        CHECK(OS_CountSemTimedWaitUntil(count, clocks[i], &deadline), OS_SEM_TIMEOUT);
        OS_time_t after = Deadline(clocks[i], 0);
        UtAssert_True(OS_TimeCompare(after, deadline) >= 0, "Deadline has elapsed");
        CHECK(OS_CountSemGetInfo(count, &info), OS_SUCCESS);
        CHECK(info.value, 0);
        CHECK(OS_BinSemGive(bin), OS_SUCCESS);
        CHECK(OS_BinSemGive(bin), OS_SUCCESS);
        CHECK(OS_CountSemGive(count), OS_SUCCESS);
        CHECK(OS_CountSemGive(count), OS_SUCCESS);
        deadline = Deadline(clocks[i], -1);
        CHECK(OS_BinSemTimedWaitUntil(bin, clocks[i], &deadline), OS_SUCCESS);
        CHECK(OS_BinSemTryTake(bin), OS_SEM_WOULD_BLOCK);
        CHECK(OS_BinSemGive(bin), OS_SUCCESS);
        CHECK(OS_BinSemTryTake(bin), OS_SUCCESS);
        CHECK(OS_CountSemTimedWaitUntil(count, clocks[i], &deadline), OS_SUCCESS);
        CHECK(OS_CountSemTryTake(count), OS_SUCCESS);
        CHECK(OS_CountSemTryTake(count), OS_SEM_WOULD_BLOCK);
        CHECK(OS_MutSemTimedWaitUntil(mutex, clocks[i], &deadline), OS_SUCCESS);
        CHECK(OS_MutSemTryTake(mutex), OS_SEM_WOULD_BLOCK);
        CHECK(OS_MutSemGive(mutex), OS_SUCCESS);
    }

    CHECK(OS_MutSemTimedWait(mutex, 0), OS_SUCCESS);
    rc = pthread_create(&thread, NULL, Contender, results);
    CHECK(rc, 0);
    if (rc == 0)
    {
        deadline = Deadline(OS_CLOCK_MONOTONIC, 2000);
        CHECK(OS_BinSemTimedWaitUntil(bin, OS_CLOCK_MONOTONIC, &deadline), OS_SUCCESS);
        CHECK(OS_CountSemTimedWaitUntil(count, OS_CLOCK_MONOTONIC, &deadline), OS_SUCCESS);
        CHECK(pthread_join(thread, NULL), 0);
        CHECK(results[0], OS_SEM_WOULD_BLOCK);
        CHECK(results[1], OS_SEM_TIMEOUT);
        CHECK(results[2], OS_SEM_TIMEOUT);
        CHECK(results[3], OS_SEM_TIMEOUT);
        CHECK(results[4], OS_SUCCESS);
        CHECK(results[5], OS_SUCCESS);
    }
    CHECK(OS_MutSemGive(mutex), OS_SUCCESS);
    CHECK(OS_MutSemDelete(mutex), OS_SUCCESS);
    CHECK(OS_CountSemDelete(count), OS_SUCCESS);
    CHECK(OS_BinSemDelete(bin), OS_SUCCESS);
    CHECK(OS_BinSemTryTake(bin), OS_ERR_INVALID_ID);
}

void UtTest_Setup(void)
{
    if (OS_API_Init() != OS_SUCCESS)
    {
        UtAssert_Abort("OS_API_Init() failed");
    }
    UtTest_AddTeardown(OS_API_Teardown, "Cleanup");
    UtTest_Add(TestClockWait, NULL, NULL, "Semaphore clocks and contention");
}
