/*
 * Copyright (c) Branko Premzel.
 *
 * SPDX-License-Identifier: MIT
 */

/***
 * @brief RTEdbg FreeRTOS trace test code.
 *
 * This file contains the test and demonstration code for the FreeRTOS trace based
 * on the RTEdbg toolkit. This is not a demonstration of correct FreeRTOS usage,
 * but rather a showcase of data logging during execution, encompassing FreeRTOS
 * trace, FreeRTOS system error trace, and application tracing. Certain elements are
 * intentionally implemented incorrectly to demonstrate the specific information
 * that is logged when FreeRTOS detects errors—for instance, when a Queue is full
 * or a Semaphore is already taken (or unavailable). The primary focus is placed
 * on the correctness of the FreeRTOS trace output, with less emphasis on whether
 * the FreeRTOSConfig.h file is set up in the most optimal and strictly correct manner.
 */


/* FreeRTOS test application for task management and trace macros */
#include <stdio.h>
#include <trace_test_fmt.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#if RTE_FREERTOS_VERSION >= 100300
#include "stream_buffer.h"
#endif
#include "TestTrace.h"
#include "test.h"


/* Configuration */
#define TASK1_STACK_SIZE    (configMINIMAL_STACK_SIZE * 2)
#define TASK2_STACK_SIZE    (configMINIMAL_STACK_SIZE * 2)
#define TASK3_STACK_SIZE    (configMINIMAL_STACK_SIZE * 2)
#define MAIN_TASK_STACK_SIZE (configMINIMAL_STACK_SIZE * 2)
#define TEST_QUEUE_LENGTH   5
#define TEST_QUEUE_ITEM_SIZE     sizeof(uint32_t)

#define STREAM_BUFFER_SIZE 100
#define STREAM_BUFFER_TRIGGER_LEVEL 1

/* Static memory for Task3 */
static StackType_t xTask3Stack[TASK3_STACK_SIZE];
static StaticTask_t xTask3Buffer;
static SemaphoreHandle_t xSemaphore;

/* Global variables */
static QueueHandle_t xTestQueue = NULL;
static volatile uint8_t task1Done = 0; /* Signal that Task1 is done */
static volatile uint8_t task3Done = 0; /* Signal that Task3 is done */
#if RTE_FREERTOS_VERSION >= 100300
static StreamBufferHandle_t xStreamBuffer;
#endif

/* Task function prototypes */
void Task1(void *pvParameters);
void Task2(void *pvParameters);
void Task3(void *pvParameters);
void MainTask(void *pvParameters);
void Signals(void *pvParameters);


#if RTE_FREERTOS_VERSION >= 100300
// Do some writing to and reading from the stream to test trace
static UBaseType_t uxBytesSent;
static size_t xBytesReceived;

void Test_stream(void)
{
    static uint8_t done;
    char cRxData[50];       // Buffer for reading data

    if (done)
    {
        return;
    }

    // Create the Stream Buffer
    xStreamBuffer = xStreamBufferCreate(STREAM_BUFFER_SIZE, STREAM_BUFFER_TRIGGER_LEVEL);

    static const char string1[] = "12345677890123456778901234567789012345677890+";

    uxBytesSent = xStreamBufferSend(xStreamBuffer, string1, sizeof(string1), 0);
    vTaskDelay(10);

    uxBytesSent = xStreamBufferSend(xStreamBuffer, string1, 12, 0);
    vTaskDelay(11);

    xBytesReceived = xStreamBufferReceive(xStreamBuffer, cRxData, 20, 44);
    vTaskDelay(12);

    xBytesReceived = xStreamBufferReceive(xStreamBuffer, cRxData, 40, 33);
    vTaskDelay(13);

    // Try to read more than available
    xBytesReceived = xStreamBufferReceive(xStreamBuffer, cRxData, 40, 22);

    done = 1;
}
#endif  // RTE_FREERTOS_VERSION >= 100300


/* Simulation of an ISR to send a notification */
void SimulateISR(void)
{
    /* Simulates an ISR that sends a notification to Task2 */
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    TaskHandle_t xTask2Handle = xTaskGetHandle("Tsk2");
    if (xTask2Handle != NULL)
    {
        vTaskNotifyGiveFromISR(xTask2Handle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}


/* The variable used to hold the queue's/semaphore's data structure. */
static StaticQueue_t xTestStaticQueue;
static StaticSemaphore_t xSemaphoreBuffer;

/* The array to use as the queue's storage area. */
static uint8_t  xTestQueueBuffer[TEST_QUEUE_LENGTH * TEST_QUEUE_ITEM_SIZE];


/* Main test function */
int test_main(void)
{
    /* Create a queue for communication between tasks */
    vQueueAddToRegistry((QueueHandle_t)&xTestStaticQueue, "Test");
    xTestQueue = xQueueCreateStatic(TEST_QUEUE_LENGTH, TEST_QUEUE_ITEM_SIZE,
                                    xTestQueueBuffer, &xTestStaticQueue);

    if (xTestQueue == NULL)
    {
        return -1;
    }

    vQueueAddToRegistry((SemaphoreHandle_t)&xSemaphoreBuffer, "Sem1");
    xSemaphore = xSemaphoreCreateBinaryStatic(&xSemaphoreBuffer);

    if (xSemaphore == NULL)
    {
        return -1;
    }


    /* Create tasks */
    if (xTaskCreate(Task1, "Tsk1", TASK1_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL) != pdPASS)
    {
        return -1;
    }

    if (xTaskCreate(Task2, "Tsk2", TASK2_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL) != pdPASS)
    {
        return -1;
    }

    /* Create Task3 statically */
    if (xTaskCreateStatic(Task3, "Tsk3", TASK3_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, xTask3Stack, &xTask3Buffer) == NULL)
    {
        return -1;
    }

    if (xTaskCreate(MainTask, "MainTsk", MAIN_TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY + 3, NULL) != pdPASS)
    {
        return -1;
    }

    if (xTaskCreate(Signals, "Signals", MAIN_TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY + 4, NULL) != pdPASS)
    {
        return -1;
    }

    /* Start the FreeRTOS scheduler */
    vTaskStartScheduler();

    /* Should never get here */
    for(;;)
        ;

    return 0;
}


/* Task1: Simulates work and sends data to the queue */
void Task1(void *pvParameters)
{
    (void)pvParameters;
    uint32_t counter = 0;

    for(;;)
    {
        /* Simulate work with a delay */
        RTE_MSG1(MSG1_TSK1_COUNTER, F_TEST, counter)
        vTaskDelay(50);

        /* Send data to the queue */
        if (xQueueSend(xTestQueue, &counter, 100) != pdPASS)
        {
            TEST_INFO("Tsk1: Error sending to queue")
        }
        else
        {
            RTE_MSG1(MSG1_TSK1_SENT_TO_QUEUE, F_TEST, counter)
        }

        counter++;

        /* If counter reaches 5, signal completion and suspend the task */
        if (counter > 11)
        {
            task1Done = 1;
            TEST_INFO("Tsk1: Finished, suspending myself")
            vTaskSuspend(NULL); /* Suspend self */
        }
    }
}


/* Task2: Receives data from the queue and notifications */
void Task2(void *pvParameters)
{
    (void)pvParameters;
    uint32_t receivedValue;

    for(;;)
    {
        // Do some virtual work
        for (uint32_t i = 0; i < 1000000; i++)
        {
            __NOP();
        }

        /* Wait for a notification from ISR or data from the queue */
        if (ulTaskNotifyTake(pdTRUE, 100) > 0)
        {
            TEST_INFO("Tsk2: Received notification from simulated ISR")
            /* Simulate processing after receiving a notification */
            vTaskDelay(22);
        }

        /* Try to receive data from the queue */
        if (xQueueReceive(xTestQueue, &receivedValue, (600)) == pdPASS)
        {
            RTE_MSG1(MSG1_TSK2_RECEIVED_FROM_QUEUE, F_TEST, receivedValue)
            /* Simulate processing with a delay */
            vTaskDelay(70);

            /* Intentionally tries to take over the semaphore multiple times so that
             * FreeRTOS reports an error that it is already occupied. */
            xSemaphoreTake(xSemaphore, 30);
        }
        else
        {
            TEST_INFO("Tsk2: Timed out receiving from queue")
        }

        /* If Task1 is done, lower the priority of Task2 */
        if (task1Done)
        {
            TEST_INFO("Tsk2: Tsk1 done, lowering my priority")
            vTaskPrioritySet(NULL, tskIDLE_PRIORITY + 1);
        }
        vTaskDelay(7);
    }
}

/* Task3: Simulates additional work and sends notifications to Task2 */
void Task3(void *pvParameters)
{
    (void)pvParameters;
    uint32_t cycleCount = 0;

    for(;;)
    {
        /* Simulate work */
        RTE_MSG1(MSG1_TSK3_EXECUTING_CYCLE, F_TEST, cycleCount)
        vTaskDelay(30);

        /* Send a notification to Task2 via the simulated ISR */
        TEST_INFO("Tsk3: Sending notification to Tsk2")
        SimulateISR();
#if RTE_FREERTOS_VERSION >= 100300
        Test_stream();
#endif

        cycleCount++;

        /* After 3 cycles, signal completion and suspend the task */
        if (cycleCount >= 9)
        {
            task3Done = 1;
            TEST_INFO("Tsk3: Finished, suspending myself")
            vTaskSuspend(NULL); /* Suspend self */
        }
    }
}


// Generate "analog" signals to demonstrate VCD analog signal view
void Signals(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        // Record start of the function.
        // This allows the calculation of the time required to run the calculation.
        RTE_MSG0(MSG0_START_ANALOG, F_ANALOG)

        uint32_t tick = uwTick;
        float signal1 = 3.F * sinf((float)tick / 12.F) + .9F * cosf((float)tick / 3.F);
        float signal2 = signal1 - 2.F * sinf((float)tick / 18.F)
                        + .8F * cosf((float)tick / 32.55F) - 2.F + (float)(tick & 15U) / 5.F;

#ifdef RTE_USE_ANY_TYPE_UNION
        /* For compilers that support type conversion with rte_any32_t union, it is
         * possible to float type parameter data in a simpler way - see below. */
        RTE_MSG2(MSG2_ANALOG_DEMO, F_ANALOG, signal1, signal2)
#else
        /* For compilers that do not support type conversion with the rte_any32_t union,
         * the float type of the data parameter must be defined as below. */
        RTE_MSG2(MSG2_ANALOG_DEMO, F_ANALOG,
                 float_par(signal1), float_par(signal2))
#endif

        vTaskDelay(2);
    }
}


/* MainTask: Supervises execution and terminates tasks */
void MainTask(void *pvParameters)
{
    (void)pvParameters;

    /* Wait for Task1 and Task3 to finish */
    while (!task1Done || !task3Done)
    {
        TEST_INFO("Main: Waiting for Tsk1 and Tsk3 to finish")
        vTaskDelay(30);

        // Do some virtual work
        for (uint32_t i = 0; i < 200000; i++)
        {
            __NOP();
        }

        /* Resume Task1 or Task3 if they are suspended but not yet done */
        TaskHandle_t xTask1Handle = xTaskGetHandle("Tsk1");
        TaskHandle_t xTask3Handle = xTaskGetHandle("Tsk3");
        if (xTask1Handle != NULL && !task1Done)
        {
            TEST_INFO("Main: Resuming Tsk1")
            vTaskResume(xTask1Handle);
        }

        if (xTask3Handle != NULL && !task3Done)
        {
            TEST_INFO("Main: Resuming Tsk3")
            vTaskResume(xTask3Handle);
        }
    }

    /* When Task1 and Task3 are done, delete Task2 */
    TEST_INFO("Main: Tsk1 and Tsk3 finished, deleting Tsk2")
    TaskHandle_t xTask2Handle = xTaskGetHandle("Tsk2");
    if (xTask2Handle != NULL)
    {
        vTaskDelete(xTask2Handle);
        TEST_INFO("Main: Tsk2 deleted")
    }
    else
    {
        TEST_INFO("Main: Error getting Tsk2 handle")
    }

    /* Send a notification to Task2 (even though it's deleted, for demonstration) */
    if (xTask2Handle != NULL)
    {
        xTaskNotify(xTask2Handle, 0, eNoAction);
        TEST_INFO("Main: Sent notification to Tsk2")
    }

    /* Delete self */
    TEST_INFO("Main: Deleting myself")
    vTaskDelete(NULL);

    /* Should never get here */
    for(;;)
        ;
}


#if tskKERNEL_VERSION_MAJOR < 11
#if ( ( configSUPPORT_STATIC_ALLOCATION == 1 ) && ( portUSING_MPU_WRAPPERS == 0 ) )

/*
 * Version of the function for FreeRTOS, where it is not implemented in the RTOS kernel.
 */
void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer,
                                    StackType_t ** ppxIdleTaskStackBuffer,
                                    uint32_t * puxIdleTaskStackSize )
{
    static StaticTask_t xIdleTaskTCB;
    static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

    *ppxIdleTaskTCBBuffer = &( xIdleTaskTCB );
    *ppxIdleTaskStackBuffer = &( uxIdleTaskStack[ 0 ] );
    *puxIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}
#endif /* #if ( ( configSUPPORT_STATIC_ALLOCATION == 1 ) && ( portUSING_MPU_WRAPPERS == 0 ) ) */

#if ( ( configSUPPORT_STATIC_ALLOCATION == 1 ) && ( portUSING_MPU_WRAPPERS == 0 ) && ( configUSE_TIMERS == 1 ) )
/*
 * This is the kernel provided implementation of vApplicationGetTimerTaskMemory()
 * to provide the memory that is used by the Timer service task. It is used when
 * configKERNEL_PROVIDED_STATIC_MEMORY is set to 1. The application can provide
 * it's own implementation of vApplicationGetTimerTaskMemory by setting
 * configKERNEL_PROVIDED_STATIC_MEMORY to 0 or leaving it undefined.
 */
    void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer,
                                         StackType_t ** ppxTimerTaskStackBuffer,
                                         uint32_t * puxTimerTaskStackSize )
    {
        static StaticTask_t xTimerTaskTCB;
        static StackType_t uxTimerTaskStack[ configTIMER_TASK_STACK_DEPTH ];

        *ppxTimerTaskTCBBuffer = &( xTimerTaskTCB );
        *ppxTimerTaskStackBuffer = &( uxTimerTaskStack[ 0 ] );
        *puxTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
    }

#endif /* #if ( ( configSUPPORT_STATIC_ALLOCATION == 1 ) && ( portUSING_MPU_WRAPPERS == 0 ) && ( configUSE_TIMERS == 1 ) ) */
#endif // tskKERNEL_VERSION_MAJOR < 11

/*------------------------------------------------------*/
/*        Hook functions for FreeRTOS (optional).       */
/* Basic error logging has been added for demo purpose. */
/*------------------------------------------------------*/

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    RTE_MSG1(MSG1_STACK_OVERFLOW_IN_TASK, F_SYSTEM, string_to_uint32(pcTaskName))

    for(;;)
        ;
}

void vApplicationMallocFailedHook(void)
{
    RTE_MSG0(MSG0_MALLOC_FAILED, F_SYSTEM);

    for(;;)
        ;
}


#include <stdint.h>
/**
 @brief   Get Link Register
 @details Returns the current value of the Link Register (LR).
 @return  LR register value
*/
#if defined ( __ICCARM__ )
// __get_LR() is EWARM intrinsic function
#elif defined ( __CC_ARM )
register uint32_t __reglr  __ASM("lr");
__STATIC_INLINE uint32_t __get_LR(void)
{
    return(__reglr);
}
#elif defined ( __GNUC__ )
__STATIC_FORCEINLINE uint32_t __get_LR (void)
{
    register uint32_t result;
    __ASM volatile ("MOV %0, LR\n" : "=r" (result) );
    return(result);
}
#else  /* if defined( __ICCARM__ ) */
#error "Unknown compiler"
#endif /* if defined( __ICCARM__ ) */


/**
  * @brief  This function is executed in case of internal kernel error.
  * @retval None
  */
void __attribute__((noinline)) __attribute__((__noreturn__)) Kernel_error(void)
{
    // Log the location from which this function has been called
    uint32_t link_reg = __get_LR();
        // Get the address of the function from which the `Error_handler()` was called.
        // Replace the __get_LR() with another one compatible with your device and compiler if necessary
    RTE_MSG1(MSG1_KERNEL_ERROR, F_SYSTEM, link_reg - 5U)
    // shutdown_the_system();
    for (;;)
        ;
  /* USER CODE END Error_Handler_Debug */
}

/*==== End of file ====*/
