#include "com_service.h"
#include "com_events.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "debug_log.h"
#include "usart/BSP_USART.h"
#include "BSP_SPI/bsp_spi.h"
#include "BSP_I2C/bsp_i2c.h"
#include "BSP_CAN/bsp_can.h"
#include <string.h>
typedef struct {
    uint8_t operation;
    uint16_t len;
    uint32_t ticket;
    union { ComConfig config; uint8_t data[COM_DATA_MAX]; } value;
} Command;
typedef struct { ComBus bus; QueueHandle_t queue; ComResult result; } Worker;
static Worker workers[COM_BUS_COUNT];
static uint32_t sequence;
static uint32_t submit(ComBus bus, Command *cmd)
{
    uint32_t ticket;
    if ((unsigned)bus >= COM_BUS_COUNT || !workers[bus].queue) return 0;
    taskENTER_CRITICAL();
    ticket = ++sequence;
    if (!ticket) ticket = ++sequence;
    taskEXIT_CRITICAL();
    cmd->ticket = ticket;
    if (xQueueSend(workers[bus].queue, cmd, 0) == pdPASS) return ticket;
    LOG_W("QUEUE", "bus=%u full; op=%u rejected", bus, cmd->operation);
    return 0;
}
uint32_t com_request_config(ComBus bus, const ComConfig *config)
{
    Command cmd = {0};
    if ((unsigned)bus >= COM_BUS_COUNT || !config || !workers[bus].queue) return 0;
    cmd.operation = COM_OP_CONFIG; cmd.value.config = *config;
    return submit(bus, &cmd);
}
static uint32_t request_data(ComBus bus, const uint8_t *data, uint16_t len, ComOperation op)
{
    Command cmd = {0};
    if ((unsigned)bus >= COM_BUS_COUNT || len > COM_DATA_MAX ||
        (!data && len) || !workers[bus].queue) return 0;
    cmd.len = len; cmd.operation = op;
    if (len) memcpy(cmd.value.data, data, len);
    return submit(bus, &cmd);
}
uint32_t com_request_send(ComBus bus, const uint8_t *data, uint16_t len)
{ return request_data(bus, data, len, COM_OP_SEND); }
uint32_t com_request_response(ComBus bus, const uint8_t *data, uint16_t len)
{
    if (bus == COM_CAN || (bus == COM_SPI && len > 32) || (bus == COM_I2C && len > 8)) return 0;
    return request_data(bus, data, len, COM_OP_RESPONSE);
}
int com_configure(ComBus bus, const ComConfig *config) { return com_request_config(bus, config) != 0; }
int com_send(ComBus bus, const uint8_t *data, uint16_t len) { return com_request_send(bus, data, len) != 0; }
int com_result(ComBus bus, uint32_t ticket, ComResult *result)
{
    int ready;
    if ((unsigned)bus >= COM_BUS_COUNT || !ticket || !result) return 0;
    taskENTER_CRITICAL();
    ready = workers[bus].result.ticket == ticket;
    if (ready) *result = workers[bus].result;
    taskEXIT_CRITICAL();
    return ready;
}
static HAL_StatusTypeDef response(ComBus bus, const uint8_t *data, uint16_t len)
{
    switch (bus) {
    case COM_UART: return bsp_uart_set_response(data, len);
    case COM_SPI: return bsp_spi_set_response(data, len);
    case COM_I2C: return bsp_i2c_set_response(data, len);
    default: return HAL_ERROR;
    }
}
static HAL_StatusTypeDef configure(ComBus bus, const ComConfig *cfg)
{
    switch (bus) {
    case COM_UART: return bsp_uart_configure(&cfg->uart);
    case COM_SPI: return bsp_spi_configure(&cfg->spi);
    case COM_I2C: return bsp_i2c_configure(&cfg->i2c);
    case COM_CAN: return bsp_can_configure(&cfg->can);
    default: return HAL_ERROR;
    }
}
static HAL_StatusTypeDef transmit(ComBus bus, uint8_t *data, uint16_t len)
{
    switch (bus) {
    case COM_UART: return bsp_uart_send(data, len);
    case COM_SPI: return bsp_spi_send(data, len);
    case COM_I2C: return bsp_i2c_send(data, len);
    case COM_CAN: return bsp_can_send(data, len);
    default: return HAL_ERROR;
    }
}
static void bus_task(void *argument)
{
    Worker *worker = argument;
    Command cmd;
    LOG_I("BUS", "task start bus=%u (0=UART2 1=SPI 2=I2C 3=CAN)", worker->bus);
    if (worker->bus == COM_UART && bsp_uart_start() != HAL_OK) {
        ComEvent e = {.bus = COM_UART}; e.bus = COM_UART; e.kind = COM_EVENT_ERROR; e.code = HAL_ERROR;
        com_event_post(&e);
    }
    for (;;) {
        if (worker->bus == COM_UART) bsp_uart_poll();
        if (worker->bus == COM_SPI) bsp_spi_poll();
        if (worker->bus == COM_I2C) bsp_i2c_poll();
        if (xQueueReceive(worker->queue, &cmd, pdMS_TO_TICKS(2)) == pdPASS) {
            LOG_D("REQUEST", "bus=%u ticket=%lu op=%u len=%u", worker->bus, (unsigned long)cmd.ticket, cmd.operation, cmd.len);
            HAL_StatusTypeDef status = cmd.operation == COM_OP_CONFIG ? configure(worker->bus, &cmd.value.config) :
                cmd.operation == COM_OP_RESPONSE ? response(worker->bus, cmd.value.data, cmd.len) :
                transmit(worker->bus, cmd.value.data, cmd.len);
            taskENTER_CRITICAL();
            worker->result.ticket = cmd.ticket;
            worker->result.status = status;
            worker->result.operation = (ComOperation)cmd.operation;
            taskEXIT_CRITICAL();
            if (status != HAL_OK)
                LOG_W("RESULT", "bus=%u ticket=%lu op=%u status=%u (1=ERROR 2=BUSY 3=TIMEOUT)",
                    worker->bus, (unsigned long)cmd.ticket, cmd.operation, status);
            else if (cmd.operation != COM_OP_SEND)
                LOG_I("RESULT", "bus=%u ticket=%lu op=%u OK stackFree=%luB", worker->bus,
                    (unsigned long)cmd.ticket, cmd.operation, (unsigned long)uxTaskGetStackHighWaterMark(NULL)*sizeof(StackType_t));
            if (cmd.operation == COM_OP_CONFIG && status == HAL_OK) {
                const ComConfig *c = &cmd.value.config;
                switch (worker->bus) {
                case COM_UART: LOG_I("UART2", "baud=%lu word=0x%lX parity=0x%lX stop=0x%lX", (unsigned long)c->uart.baudrate,
                    (unsigned long)c->uart.wordlength, (unsigned long)c->uart.parity, (unsigned long)c->uart.stopbits); break;
                case COM_SPI: LOG_I("SPI", "mode=0x%lX CPOL=0x%lX CPHA=0x%lX divider=0x%lX", (unsigned long)c->spi.mode,
                    (unsigned long)c->spi.cpol, (unsigned long)c->spi.cpha, (unsigned long)c->spi.baudrate); break;
                case COM_I2C: LOG_I("I2C", "slave=%u addr7=0x%02X read=%u", c->i2c.mode, c->i2c.address >> 1, c->i2c.len); break;
                case COM_CAN: LOG_I("CAN", "baud=%lu mode=0x%lX id=0x%lX ext=%u rtr=%u", (unsigned long)c->can.baudrate,
                    (unsigned long)c->can.mode, (unsigned long)c->can.id, c->can.extended, c->can.remote); break;
                default: break;
                }
            }
            if (cmd.operation == COM_OP_CONFIG || status != HAL_OK) {
                ComEvent e = {.bus = COM_UART}; e.bus = worker->bus;
                e.kind = cmd.operation == COM_OP_CONFIG ? COM_EVENT_CONFIG : COM_EVENT_ERROR;
                e.code = status;
                if (cmd.operation == COM_OP_CONFIG && status == HAL_OK) memcpy(e.data, &cmd.value.config, sizeof(ComConfig));
                com_event_post(&e);
            }
        }
    }
}
int com_service_init(void)
{
    static const char *names[] = {"uart", "spi", "i2c", "can"};
    unsigned i;
    for (i = 0; i < COM_BUS_COUNT; ++i) {
        workers[i].bus = (ComBus)i;
        workers[i].queue = xQueueCreate(8, sizeof(Command));
        if (!workers[i].queue || xTaskCreate(bus_task, names[i], 768, &workers[i], 2, NULL) != pdPASS) return 0;
    }
    return 1;
}
