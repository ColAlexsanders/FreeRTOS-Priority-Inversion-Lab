/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "portmacro.h"
#include "projdefs.h"
#include "task.h"
#include "semphr.h"
#include "uart.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef LAB_USE_PRIORITY_INHERITANCE
#define LAB_USE_PRIORITY_INHERITANCE 1
#endif

static SemaphoreHandle_t xLock;

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
static SemaphoreHandle_t xStartL;
static SemaphoreHandle_t xStartM;
static SemaphoreHandle_t xStartH;
static SemaphoreHandle_t xCycleDone;
#endif

TickType_t critical_section_time_max = 50;
TickType_t medium_priority_task_work_time = 500;

static void prvCreateLock(void)
{
#if (LAB_USE_PRIORITY_INHERITANCE == 1)
    xLock = xSemaphoreCreateMutex();
#else
    xLock = xSemaphoreCreateBinary();
#endif
    /* can be used for the priority inheritance branch and the no priority
     * inheritance branch so that the semaphore doesn't get a NULL handle,
     * allowing it to get found in memory for later management */
    configASSERT(xLock != NULL);

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
    xSemaphoreGive(xLock);
#endif
}

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
static void prvCreateCycleTrigger(void)
{
    xStartL = xSemaphoreCreateBinary();
    xStartM = xSemaphoreCreateBinary();
    xStartH = xSemaphoreCreateBinary();

    /* Max count is 3. Initial count is 3 so the first cycle can start. */
    xCycleDone = xSemaphoreCreateCounting(3, 3);

    configASSERT(xStartL != NULL);
    configASSERT(xStartM != NULL);
    configASSERT(xStartH != NULL);
    configASSERT(xCycleDone != NULL);
}

static void prvCycleStarterTask(void *pvParameters)
{
    (void)pvParameters;

    while (true)
    {
        /* Wait for L, H, and M to finish the previous cycle. */
        xSemaphoreTake(xCycleDone, portMAX_DELAY);
        xSemaphoreTake(xCycleDone, portMAX_DELAY);
        xSemaphoreTake(xCycleDone, portMAX_DELAY);

        /* Space the cycles out so the UART output stays readable. */
        vTaskDelay(pdMS_TO_TICKS(1000));

        /* L starts first; it releases H and M after taking the lock. */
        xSemaphoreGive(xStartL);
    }
}
#endif

/* FreeRTOS Hooks */
void vApplicationMallocFailedHook(void)
{
    /* vApplicationMallocFailedHook() will only be called if
     * configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h.  It is a hook
     * function that will get called if a call to pvPortMalloc() fails.
     * pvPortMalloc() is called internally by the kernel whenever a task, queue,
     * timer or semaphore is created using the dynamic allocation (as opposed to
     * static allocation) option.  It is also called by various parts of the
     * demo application.  If heap_1.c, heap_2.c or heap_4.c is being used, then
     * the size of the	heap available to pvPortMalloc() is defined by
     * configTOTAL_HEAP_SIZE in FreeRTOSConfig.h, and the xPortGetFreeHeapSize()
     * API function can be used to query the amount of free heap space that
     * remains (although it does not provide information on how the remaining
     * heap might be fragmented).  See http://www.freertos.org/a00111.html for
     * more information. */
    printf( "\r\n\r\nMalloc failed\r\n" );
    portDISABLE_INTERRUPTS();

    for( ; ; )
    {
    }
}

void vApplicationTickHook(void)
{
    /* This function will be called by each tick interrupt if
    * configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h.  User code can be
    * added here, but the tick hook is called from an interrupt context, so
    * code must not attempt to block, and only the interrupt safe FreeRTOS API
    * functions can be used (those that end in FromISR()). */

}

void * malloc(size_t size)
{
    (void) size;

    /* This project uses heap_4 so doesn't set up a heap for use by the C
     * library - but something is calling the C library malloc().  See
     * https://freertos.org/a00111.html for more information. */
    printf("\r\n\r\nUnexpected call to malloc() - should be usine pvPortMalloc()\r\n");
    portDISABLE_INTERRUPTS();

    /* default signature from the original code so I am keeping this instead
     * of using a while true loop */
    for( ; ; )
    {
    }
}
/* ------------------------------------------------------------- */

static void prvLowPriorityTask(void *pvParameters)
{
    /* I just have this here because my LSP warns me if its gone
     * despite me passing parameters to the function in main 
     * anyway and its annoying */
    (void)pvParameters;

    while (true)
    {
#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreTake(xStartL, portMAX_DELAY);
#endif
        printf("The low priority task is trying to take the mutex and enter the critical section...\n");
        TickType_t start_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        xSemaphoreTake(xLock, portMAX_DELAY);
        TickType_t time_waited = (xTaskGetTickCount() * portTICK_PERIOD_MS) - start_time;
        /* cast to an unsigned int because printf-stdarg.c doesn't support 
         * length-modifiers (%lu for unsigned long) */
        printf("The low priority task now holds the mutex. Took %u ms to get it\n", (unsigned int)time_waited);

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        /* L owns the lock now; release H and M. */
        xSemaphoreGive(xStartH);
        xSemaphoreGive(xStartM);
#endif

        TickType_t enter_critical_section_time = xTaskGetTickCount() * portTICK_PERIOD_MS;

        while ((xTaskGetTickCount() * portTICK_PERIOD_MS) - enter_critical_section_time < critical_section_time_max);
        
        printf("The low priority task is now releasing the lock\n");
        xSemaphoreGive(xLock);

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreGive(xCycleDone);
#else
        /* sleep so the low priority task doesn't immediately try to
         * acquire the lock */
        vTaskDelay(pdMS_TO_TICKS(1000));
#endif

    }
}

static void prvMediumPriorityTask(void *pvParameters)
{
    (void)pvParameters;

#if (LAB_USE_PRIORITY_INHERITANCE == 1)
    vTaskDelay(pdMS_TO_TICKS(10));
#endif

    while (true)
    {
#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreTake(xStartM, portMAX_DELAY);
#endif
        printf("uh oh we got the CPU hog here at medium priority on some nonsense!\n");
        TickType_t start_hogging_processor_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        while ((xTaskGetTickCount() * portTICK_PERIOD_MS) - start_hogging_processor_time < medium_priority_task_work_time);

        printf("Finally the CPU hog is done...for now\n");

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreGive(xCycleDone);
#else
        vTaskDelay(pdMS_TO_TICKS(1000));
#endif
    }
}

static void prvHighPriorityTask(void *pvParameters)
{
    (void)pvParameters;

#if (LAB_USE_PRIORITY_INHERITANCE == 1)
    /* let the low priority task acquire the mutex first */
    vTaskDelay(pdMS_TO_TICKS(10));
#endif

    while(true)
    {
#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreTake(xStartH, portMAX_DELAY);
#endif
        TickType_t start_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        printf("The high priority task is trying to grab the mutex and enter the critical section\n");
        xSemaphoreTake(xLock, portMAX_DELAY);
        TickType_t time_waited = (xTaskGetTickCount() * portTICK_PERIOD_MS) - start_time;
        printf("The high priority process waited %u ms for the lock\n", (unsigned int)time_waited);

        TickType_t enter_critical_section_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        while ((xTaskGetTickCount() * portTICK_PERIOD_MS) - enter_critical_section_time < critical_section_time_max);
        
        printf("The high priority task is now releasing the lock\n");
        xSemaphoreGive(xLock);

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
        xSemaphoreGive(xCycleDone);
#else
        vTaskDelay(pdMS_TO_TICKS(1000));
#endif
    }
}

int main(void)
{
    /* Hardware initialisation.  printf() output uses the UART for IO. */
    vUARTInit();

#if (LAB_USE_PRIORITY_INHERITANCE == 1)
    printf("Lab mode: mutex with priority inheritance\n");
#else
    printf("Lab mode: binary semaphore, no priority inheritance\n");
#endif

    prvCreateLock();

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
    prvCreateCycleTrigger();
#endif

    xTaskCreate(prvLowPriorityTask, "L", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    
    xTaskCreate(prvMediumPriorityTask, "M", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
    xTaskCreate(prvHighPriorityTask, "H", configMINIMAL_STACK_SIZE, NULL, 3, NULL); 

#if (LAB_USE_PRIORITY_INHERITANCE == 0)
    xTaskCreate(prvCycleStarterTask, "Starter", configMINIMAL_STACK_SIZE, NULL, 4, NULL);
#endif
    
    vTaskStartScheduler();

    return EXIT_SUCCESS;
}
