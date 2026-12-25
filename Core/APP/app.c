#include "app.h"
#include "com_service.h"
#include "com_events.h"
#include "main_ui.h"
#include "main.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "FreeRTOS.h"
#include "task.h"
#include "debug_log.h"
static void lvgl_log(const char *message) { LOG_W("LVGL", "%s", message); }
static void log_event(const ComEvent *event)
{
    if (event->kind == COM_EVENT_ERROR)
        LOG_E("BUS", "bus=%u port=%u code=0x%08lX", event->bus, event->port, (unsigned long)event->code);
#if DEBUG_LOG_LEVEL >= 4
    else if (event->kind == COM_EVENT_TX || event->kind == COM_EVENT_RX) {
        unsigned i, length = event->remote ? 0 : event->len;
        char bytes[16*3+1];
        static const char hex[] = "0123456789ABCDEF";
        if (length > 16) length = 16;
        for (i = 0; i < length; ++i) {
            bytes[i*3] = hex[event->data[i] >> 4]; bytes[i*3+1] = hex[event->data[i] & 15]; bytes[i*3+2] = ' ';
        }
        bytes[length*3] = 0;
        LOG_D("BUS", "bus=%u %s port=%u ID=%lX RTR=%u len=%u %s%s", event->bus,
            event->kind == COM_EVENT_TX ? "TX" : "RX", event->port, (unsigned long)event->id,
            event->remote, event->len, bytes, !event->remote && event->len > 16 ? "..." : "");
    }
#endif
}
static void gui_task(void *argument)
{
    ComEvent event;
    uint32_t dropped = 0, health = 0;
    (void)argument;
    master_ui();
    LOG_I("GUI", "ready 480x320, CJK font enabled");
    for (;;) {
        unsigned budget = 12;
        while (budget-- && com_event_read(&event)) { log_event(&event); com_ui_event(&event); }
        if (com_events_dropped() != dropped) {
            dropped = com_events_dropped();
            com_ui_status("Log queue overflow; some events lost");
        }
        lv_timer_handler();
        if ((uint32_t)(HAL_GetTick() - health) >= 10000U) {
            lv_mem_monitor_t mem;
            health = HAL_GetTick(); lv_mem_monitor(&mem);
            LOG_I("HEALTH", "heap=%lu min=%lu GUIstack=%luB LVfree=%lu max=%lu evtDrop=%lu logDrop=%lu",
                (unsigned long)xPortGetFreeHeapSize(), (unsigned long)xPortGetMinimumEverFreeHeapSize(),
                (unsigned long)uxTaskGetStackHighWaterMark(NULL)*sizeof(StackType_t),
                (unsigned long)mem.free_size, (unsigned long)mem.free_biggest_size,
                (unsigned long)dropped, (unsigned long)debug_log_dropped());
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
void app_com(void)
{
    lv_init();
    lv_log_register_print_cb(lvgl_log);
    lv_port_disp_init();
    lv_port_indev_init();
    LOG_I("APP", "LVGL initialized; creating bus and GUI tasks");
    if (!com_events_init() || !com_service_init() ||
        xTaskCreate(gui_task, "gui", 4096, NULL, 3, NULL) != pdPASS) Error_Handler();
    LOG_I("APP", "scheduler start; free heap=%lu", (unsigned long)xPortGetFreeHeapSize());
    vTaskStartScheduler();
    Error_Handler();
}

void app_assert_failed(const char *file, int line)
{ (void)file; (void)line; debug_log_panic("FreeRTOS assert"); Error_Handler(); }
void vApplicationMallocFailedHook(void) { debug_log_panic("FreeRTOS malloc failed"); Error_Handler(); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{ (void)task; (void)name; debug_log_panic("FreeRTOS stack overflow"); Error_Handler(); }
