/* Deterministic virtual peer for the desktop UI. No physical I/O. */
#include <string.h>
#include "main.h"
#include "com_service.h"
#include "COM_UI.h"

typedef struct {
    ComConfig config;
    ComResult pending;
    uint32_t started;
    uint8_t bytes[COM_DATA_MAX];
    uint16_t length;
} Channel;

static Channel channels[COM_BUS_COUNT];
static uint32_t sequence;

static uint32_t submit(ComBus bus, ComOperation op, const uint8_t *data, uint16_t length)
{
    if ((unsigned)bus >= COM_BUS_COUNT || length > COM_DATA_MAX || (length && !data))
        return 0;
    Channel *ch = &channels[bus];
    if (ch->pending.ticket) return 0;
    if (++sequence == 0) ++sequence;
    ch->pending = (ComResult){sequence, HAL_OK, op};
    ch->started = lv_tick_get();
    ch->length = length;
    if (length) memcpy(ch->bytes, data, length);
    return sequence;
}

uint32_t com_request_config(ComBus bus, const ComConfig *config)
{
    if (!config) return 0;
    uint32_t ticket = submit(bus, COM_OP_CONFIG, NULL, 0);
    if (ticket) channels[bus].config = *config;
    return ticket;
}

uint32_t com_request_send(ComBus bus, const uint8_t *data, uint16_t length)
{
    return submit(bus, COM_OP_SEND, data, length);
}

uint32_t com_request_response(ComBus bus, const uint8_t *data, uint16_t length)
{
    return submit(bus, COM_OP_RESPONSE, data, length);
}

static void transfer(ComBus bus, Channel *ch)
{
    ComEvent e = {.bus = bus, .kind = COM_EVENT_TX, .len = ch->length};
    memcpy(e.data, ch->bytes, e.len);
    if (bus == COM_UART) e.port = 2;
    if (bus == COM_CAN) {
        e.id = ch->config.can.id;
        e.remote = ch->config.can.remote;
        e.extended = ch->config.can.extended;
    }
    if (bus == COM_I2C) {
        if (e.len < 2) return;
        if (e.data[0] == 1) {
            e.kind = COM_EVENT_RX;
            e.len = ch->config.i2c.len;
            for (unsigned i = 0; i < e.len; ++i) e.data[i] = (uint8_t)(0xA0 + i);
        } else {
            e.len -= 2;
            memmove(e.data, e.data + 2, e.len);
        }
    }
    com_ui_event(&e);
    if (bus == COM_UART || bus == COM_SPI ||
        (bus == COM_CAN && (ch->config.can.mode == CAN_MODE_LOOPBACK ||
                           ch->config.can.mode == CAN_MODE_SILENT_LOOPBACK))) {
        e.kind = COM_EVENT_RX;
        com_ui_event(&e);
    }
}

int com_result(ComBus bus, uint32_t ticket, ComResult *result)
{
    if ((unsigned)bus >= COM_BUS_COUNT || !ticket || !result) return 0;
    Channel *ch = &channels[bus];
    if (ch->pending.ticket != ticket || lv_tick_elaps(ch->started) < 250) return 0;
    *result = ch->pending;
    ch->pending.ticket = 0;
    if (result->operation == COM_OP_SEND) transfer(bus, ch);
    return 1;
}
