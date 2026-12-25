#include "FreeRTOS.h"
int xTaskCreate(void (*function)(void *), const char *name, unsigned stack, void *arg, unsigned priority, TaskHandle_t *handle);
void vTaskDelay(unsigned ticks);
unsigned uxTaskGetStackHighWaterMark(TaskHandle_t task);
