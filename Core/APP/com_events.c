#include "com_events.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include <string.h>
static QueueHandle_t events;
static volatile uint32_t dropped;
int com_events_init(void) { events = xQueueCreate(32, sizeof(ComEvent)); return events != NULL; }
int com_event_read(ComEvent *e) { return events && xQueueReceive(events, e, 0) == pdPASS; }
uint32_t com_events_dropped(void) { return dropped; }
void com_event_post(const ComEvent *e)
{
    if (!events || xQueueSend(events, e, 0) != pdPASS) {
        taskENTER_CRITICAL(); ++dropped; taskEXIT_CRITICAL();
    }
}
void com_event_post_isr(const ComEvent *e)
{
    BaseType_t wake = pdFALSE;
    if (!events || xQueueSendFromISR(events, e, &wake) != pdPASS) {
        UBaseType_t mask = taskENTER_CRITICAL_FROM_ISR();
        ++dropped; taskEXIT_CRITICAL_FROM_ISR(mask);
    }
    portYIELD_FROM_ISR(wake);
}
static void make_data(ComEvent *e, ComBus bus, ComEventKind kind, const uint8_t *data, uint16_t len)
{
    memset(e, 0, sizeof(*e)); e->bus = bus; e->kind = kind;
    e->len = len > COM_DATA_MAX ? COM_DATA_MAX : len;
    if (e->len) memcpy(e->data, data, e->len);
}
void com_data_post(ComBus bus, ComEventKind kind, const uint8_t *data, uint16_t len)
{ ComEvent e; make_data(&e, bus, kind, data, len); com_event_post(&e); }
void com_data_post_isr(ComBus bus, ComEventKind kind, const uint8_t *data, uint16_t len)
{ ComEvent e; make_data(&e, bus, kind, data, len); com_event_post_isr(&e); }
void com_error_post_isr(ComBus bus, uint32_t code)
{ ComEvent e = {.bus = COM_UART}; e.bus = bus; e.kind = COM_EVENT_ERROR; e.code = code; com_event_post_isr(&e); }
