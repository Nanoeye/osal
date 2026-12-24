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
 *
 * Declarations and prototypes for mutexes
 */

#ifndef OSAPI_MUTEX_H
#define OSAPI_MUTEX_H

#include "osconfig.h"
#include "common_types.h"
#include "osapi-clock.h"

/** POSIX mutex creation options. Zero preserves recursive locking. */
#define OS_MUTSEM_OPT_DEFAULT       0x00000000U
#define OS_MUTSEM_OPT_RECURSIVE     0x00000000U
#define OS_MUTSEM_OPT_NON_RECURSIVE 0x00000001U

/** @brief OSAL mutex properties */
typedef struct
{
    char      name[OS_MAX_API_NAME];
    osal_id_t creator;
} OS_mut_sem_prop_t;

/** @defgroup OSAPIMutex OSAL Mutex APIs
 * @{
 */

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Creates a mutex semaphore
 *
 * Mutex semaphores are always created in the unlocked (full) state.
 *
 * @param[out]  sem_id will be set to the non-zero ID of the newly-created resource @nonnull
 * @param[in]   sem_name the name of the new resource to create @nonnull
 * @param[in]   options OS_MUTSEM_OPT_DEFAULT or OS_MUTSEM_OPT_NON_RECURSIVE when supported by the backend.
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_INVALID_POINTER if sem_id or sem_name are NULL
 * @retval #OS_ERR_NAME_TOO_LONG name length including null terminator greater than #OS_MAX_API_NAME
 * @retval #OS_ERR_NO_FREE_IDS if there are no more free mutex Ids
 * @retval #OS_ERR_NAME_TAKEN if there is already a mutex with the same name
 * @retval #OS_SEM_FAILURE if the OS call failed @covtest
 */
int32 OS_MutSemCreate(osal_id_t *sem_id, const char *sem_name, uint32 options);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Releases the mutex object referenced by sem_id.
 *
 * If there are threads blocked on the mutex object referenced by
 * mutex when this function is called, resulting in the mutex becoming
 * available, the scheduling policy shall determine which thread shall
 * acquire the mutex.
 *
 * @param[in] sem_id The object ID to operate on
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_ERR_INVALID_ID if the id passed in is not a valid mutex
 * @retval #OS_SEM_FAILURE if an unspecified error occurs @covtest
 */
int32 OS_MutSemGive(osal_id_t sem_id);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Acquire the mutex object referenced by sem_id.
 *
 * If the mutex is already locked, the calling thread shall
 * block until the mutex becomes available. This operation shall
 * return with the mutex object referenced by mutex in the locked state
 * with the calling thread as its owner.
 *
 * @param[in] sem_id The object ID to operate on
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_ERR_INVALID_ID the id passed in is not a valid mutex
 * @retval #OS_SEM_FAILURE if an unspecified error occurs @covtest
 */
int32 OS_MutSemTake(osal_id_t sem_id);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Attempt to acquire the mutex object without blocking
 *
 * The function attempts to acquire the mutex object referenced by sem_id
 * immediately. If the mutex is currently unavailable, it returns immediately
 * with #OS_SEM_WOULD_BLOCK instead of blocking the calling task.
 *
 * @param[in] sem_id The object ID to operate on
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_SEM_WOULD_BLOCK if the mutex could not be acquired immediately
 * @retval #OS_ERR_INVALID_ID the id passed in is not a valid mutex
 * @retval #OS_ERR_OPERATION_NOT_SUPPORTED if the backend does not support this operation
 * @retval #OS_SEM_FAILURE if an unspecified failure occurs @covtest
 */
int32 OS_MutSemTryTake(osal_id_t sem_id);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Acquire the mutex object with a relative monotonic timeout
 *
 * The function acquires the mutex object referenced by sem_id, waiting up to
 * msecs milliseconds on the monotonic clock. If the mutex cannot be acquired
 * before the timeout expires, it returns #OS_SEM_TIMEOUT.
 *
 * @param[in] sem_id The object ID to operate on
 * @param[in] msecs  The maximum amount of time to block, in milliseconds
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_SEM_TIMEOUT if the mutex was not acquired before the timeout expired
 * @retval #OS_ERR_INVALID_ID the id passed in is not a valid mutex
 * @retval #OS_ERR_OPERATION_NOT_SUPPORTED if the backend does not support clock-selectable waits
 * @retval #OS_SEM_FAILURE if an unspecified failure occurs @covtest
 */
int32 OS_MutSemTimedWait(osal_id_t sem_id, uint32 msecs);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Acquire the mutex object before an absolute deadline
 *
 * The function acquires the mutex object referenced by sem_id, waiting at most
 * until the absolute deadline in the selected clock domain. An immediately
 * available mutex can still be acquired even if the deadline has already expired.
 *
 * @param[in] sem_id     The object ID to operate on
 * @param[in] clock_type The clock domain of the deadline (#OS_CLOCK_REALTIME or #OS_CLOCK_MONOTONIC)
 * @param[in] deadline   Pointer to the absolute deadline time @nonnull
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_SEM_TIMEOUT if the mutex was not acquired before the deadline
 * @retval #OS_INVALID_POINTER if deadline is NULL
 * @retval #OS_ERR_INVALID_ARGUMENT if clock_type is not a valid clock domain
 * @retval #OS_ERR_INVALID_ID the id passed in is not a valid mutex
 * @retval #OS_ERR_OPERATION_NOT_SUPPORTED if the backend does not support clock-selectable waits
 * @retval #OS_SEM_FAILURE if an unspecified failure occurs @covtest
 */
int32 OS_MutSemTimedWaitUntil(osal_id_t sem_id, OS_clock_type_t clock_type, const OS_time_t *deadline);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Deletes the specified Mutex Semaphore.
 *
 * Delete the semaphore.  This also frees the respective sem_id such that it can be
 * used again when another is created.
 *
 * @param[in] sem_id The object ID to delete
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_ERR_INVALID_ID if the id passed in is not a valid mutex
 * @retval #OS_SEM_FAILURE if an unspecified error occurs @covtest
 */
int32 OS_MutSemDelete(osal_id_t sem_id);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Find an existing mutex ID by name
 *
 * This function tries to find a mutex sem Id given the name of a mut_sem.
 * The id is returned through sem_id
 *
 * @param[out] sem_id will be set to the ID of the existing resource
 * @param[in]  sem_name the name of the existing resource to find @nonnull
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_INVALID_POINTER is semid or sem_name are NULL pointers
 * @retval #OS_ERR_NAME_TOO_LONG name length including null terminator greater than #OS_MAX_API_NAME
 * @retval #OS_ERR_NAME_NOT_FOUND if the name was not found in the table
 */
int32 OS_MutSemGetIdByName(osal_id_t *sem_id, const char *sem_name);

/*-------------------------------------------------------------------------------------*/
/**
 * @brief Fill a property object buffer with details regarding the resource
 *
 * This function will pass back a pointer to structure that contains
 * all of the relevant info( name and creator) about the specified mutex
 * semaphore.
 *
 * @param[in]  sem_id The object ID to operate on
 * @param[out] mut_prop The property object buffer to fill @nonnull
 *
 * @return Execution status, see @ref OSReturnCodes
 * @retval #OS_SUCCESS @copybrief OS_SUCCESS
 * @retval #OS_ERR_INVALID_ID if the id passed in is not a valid semaphore
 * @retval #OS_INVALID_POINTER if the mut_prop pointer is null
 */
int32 OS_MutSemGetInfo(osal_id_t sem_id, OS_mut_sem_prop_t *mut_prop);
/**@}*/

#endif /* OSAPI_MUTEX_H */
