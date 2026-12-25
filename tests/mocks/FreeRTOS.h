#ifndef MOCK_RTOS
#define MOCK_RTOS
#include <stdint.h>
#include <stddef.h>
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef unsigned TickType_t;
typedef uint32_t StackType_t;
typedef void *TaskHandle_t;
#define pdPASS 1
#define pdFALSE 0
#define pdMS_TO_TICKS(x) (x)
#define taskENTER_CRITICAL() ((void)0)
#define taskEXIT_CRITICAL() ((void)0)
#endif
