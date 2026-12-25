#ifndef COM_EVENTS_H
#define COM_EVENTS_H
#include "com_types.h"
int com_events_init(void);
int com_event_read(ComEvent *event);
void com_event_post(const ComEvent *event);
void com_event_post_isr(const ComEvent *event);
void com_data_post(ComBus bus, ComEventKind kind, const uint8_t *data, uint16_t len);
void com_data_post_isr(ComBus bus, ComEventKind kind, const uint8_t *data, uint16_t len);
void com_error_post_isr(ComBus bus, uint32_t code);
uint32_t com_events_dropped(void);
#endif
