/************************************************************************
 * NASA Docket No. GSC-19,200-1, and identified as "cFS Draco"
 *
 * Copyright (c) 2023 United States Government as represented by the
 * Administrator of the National Aeronautics and Space Administration.
 * All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License. You may obtain
 * a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ************************************************************************/

/**
 * \file
 * \ingroup  posix
 * \author   joseph.p.hickey@nasa.gov
 *
 */

/****************************************************************************************
                                    INCLUDE FILES
 ***************************************************************************************/

#include "os-posix.h"
#ifdef OSAL_HAS_SEM_CLOCKWAIT
#include "os-impl-sem-clock.h"
#endif
#include "os-shared-mutex.h"
#include "os-shared-idmap.h"
#include "os-impl-mutex.h"

/* Tables where the OS object information is stored */
OS_impl_mutex_internal_record_t OS_impl_mutex_table[OS_MAX_MUTEXES];

/****************************************************************************************
                                  MUTEX API
 ***************************************************************************************/

/*----------------------------------------------------------------
 *
 *  Purpose: Local helper routine, not part of OSAL API.
 *
 *-----------------------------------------------------------------*/
int32 OS_Posix_MutexAPI_Impl_Init(void)
{
    memset(OS_impl_mutex_table, 0, sizeof(OS_impl_mutex_table));
    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemCreate_Impl(const OS_object_token_t *token, uint32 options)
{
    int                              return_code;
    pthread_mutexattr_t              mutex_attr;
    OS_impl_mutex_internal_record_t *impl;

    impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);

    /*
    ** initialize the attribute with default values
    */
    return_code = pthread_mutexattr_init(&mutex_attr);
    if (return_code != 0)
    {
        OS_DEBUG("Error: Mutex could not be created. pthread_mutexattr_init failed ID = %lu: %s\n",
                 OS_ObjectIdToInteger(OS_ObjectIdFromToken(token)),
                 strerror(return_code));
        return OS_SEM_FAILURE;
    }

    /*
    ** Allow the mutex to use priority inheritance
    */
    return_code = pthread_mutexattr_setprotocol(&mutex_attr, PTHREAD_PRIO_INHERIT);
    if (return_code != 0)
    {
        OS_DEBUG("Error: Mutex could not be created. pthread_mutexattr_setprotocol failed ID = %lu: %s\n",
                 OS_ObjectIdToInteger(OS_ObjectIdFromToken(token)),
                 strerror(return_code));
        pthread_mutexattr_destroy(&mutex_attr);
        return OS_SEM_FAILURE;
    }

    /*
    **  Keep recursive locking by default for existing users.
    */
    return_code = pthread_mutexattr_settype(&mutex_attr, options == OS_MUTSEM_OPT_NON_RECURSIVE
                                                           ? PTHREAD_MUTEX_NORMAL
                                                           : PTHREAD_MUTEX_RECURSIVE);
    if (return_code != 0)
    {
        OS_DEBUG("Error: Mutex could not be created. pthread_mutexattr_settype failed ID = %lu: %s\n",
                 OS_ObjectIdToInteger(OS_ObjectIdFromToken(token)),
                 strerror(return_code));
        pthread_mutexattr_destroy(&mutex_attr);
        return OS_SEM_FAILURE;
    }

    /*
    ** create the mutex
    ** upon successful initialization, the state of the mutex becomes initialized and unlocked
    */
    return_code = pthread_mutex_init(&impl->id, &mutex_attr);
    pthread_mutexattr_destroy(&mutex_attr);
    if (return_code != 0)
    {
        OS_DEBUG("Error: Mutex could not be created. ID = %lu: %s\n",
                 OS_ObjectIdToInteger(OS_ObjectIdFromToken(token)),
                 strerror(return_code));
        return OS_SEM_FAILURE;
    }

    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemDelete_Impl(const OS_object_token_t *token)
{
    int                              status;
    OS_impl_mutex_internal_record_t *impl;

    impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);

    status = pthread_mutex_destroy(&(impl->id)); /* 0 = success */

    if (status != 0)
    {
        return OS_SEM_FAILURE;
    }

    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemGive_Impl(const OS_object_token_t *token)
{
    int                              status;
    OS_impl_mutex_internal_record_t *impl;

    impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);

    /*
     ** Unlock the mutex
     */
    status = pthread_mutex_unlock(&(impl->id));
    if (status != 0)
    {
        return OS_SEM_FAILURE;
    }

    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTake_Impl(const OS_object_token_t *token)
{
    int                              status;
    OS_impl_mutex_internal_record_t *impl;

    impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);

    /*
    ** Lock the mutex
    */
    status = pthread_mutex_lock(&(impl->id));
    if (status != 0)
    {
        return OS_SEM_FAILURE;
    }

    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemGetInfo_Impl(const OS_object_token_t *token, OS_mut_sem_prop_t *mut_prop)
{
    return OS_SUCCESS;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTryTake_Impl(const OS_object_token_t *token)
{
    OS_impl_mutex_internal_record_t *impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);
    int status = pthread_mutex_trylock(&impl->id);

    return status == 0 ? OS_SUCCESS : (status == EBUSY ? OS_SEM_WOULD_BLOCK : OS_SEM_FAILURE);
}

#ifdef OSAL_HAS_SEM_CLOCKWAIT
/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTimedWaitUntil_Impl(const OS_object_token_t *token, OS_clock_type_t clock_type,
                                   const OS_time_t *deadline)
{
    OS_impl_mutex_internal_record_t *impl = OS_OBJECT_TABLE_GET(OS_impl_mutex_table, *token);
    struct timespec ts = OS_Posix_SemDeadline(*deadline);
    int status = pthread_mutex_clocklock(&impl->id, OS_Posix_SemClock(clock_type), &ts);

    return status == 0 ? OS_SUCCESS : (status == ETIMEDOUT ? OS_SEM_TIMEOUT : OS_SEM_FAILURE);
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTimedWait_Impl(const OS_object_token_t *token, uint32 msecs)
{
    OS_time_t deadline;

    if (OS_GetMonotonicTime(&deadline) != OS_SUCCESS)
    {
        return OS_SEM_FAILURE;
    }
    deadline = OS_TimeAdd(deadline, OS_TimeFromTotalMilliseconds(msecs));
    return OS_MutSemTimedWaitUntil_Impl(token, OS_CLOCK_MONOTONIC, &deadline);
}
#else
/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTimedWaitUntil_Impl(const OS_object_token_t *token, OS_clock_type_t clock_type,
                                   const OS_time_t *deadline)
{
    return OS_ERR_OPERATION_NOT_SUPPORTED;
}

/*----------------------------------------------------------------
 *
 *  Purpose: Implemented per internal OSAL API
 *           See prototype for argument/return detail
 *
 *-----------------------------------------------------------------*/
int32 OS_MutSemTimedWait_Impl(const OS_object_token_t *token, uint32 msecs)
{
    return OS_ERR_OPERATION_NOT_SUPPORTED;
}
#endif
