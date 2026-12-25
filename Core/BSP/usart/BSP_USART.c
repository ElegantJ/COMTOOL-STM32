#include "BSP_USART.h"
#include "com_events.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#define UART_DMA_SIZE 128U
static uint8_t rx[UART_DMA_SIZE];
static uint16_t position;
static volatile uint8_t recover;
static uint8_t response[COM_DATA_MAX];
static volatile uint8_t response_len, request_len, requests;
HAL_StatusTypeDef bsp_uart_set_response(const uint8_t *data, uint16_t len)
{
    if (len > sizeof(response) || (!data && len)) return HAL_ERROR;
    taskENTER_CRITICAL();
    if (len) memcpy(response, data, len);
    response_len = len; request_len = requests = 0;
    taskEXIT_CRITICAL();
    return HAL_OK;
}
/* U2 is the external communication connector; U1 is CH340C debug only. */
static HAL_StatusTypeDef start(void)
{
    position = 0;
    return HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rx, UART_DMA_SIZE);
}
HAL_StatusTypeDef bsp_uart_start(void) { return start(); }
HAL_StatusTypeDef bsp_uart_configure(const UART_Config_t *cfg)
{
    if (!cfg || !cfg->baudrate || cfg->baudrate > 1000000 ||
        (cfg->wordlength != UART_WORDLENGTH_8B && cfg->wordlength != UART_WORDLENGTH_9B) ||
        (cfg->wordlength == UART_WORDLENGTH_9B && cfg->parity == UART_PARITY_NONE) ||
        (cfg->stopbits != UART_STOPBITS_1 && cfg->stopbits != UART_STOPBITS_2) ||
        (cfg->parity != UART_PARITY_NONE && cfg->parity != UART_PARITY_ODD && cfg->parity != UART_PARITY_EVEN)) return HAL_ERROR;
    if (HAL_UART_Abort(&huart2) != HAL_OK || HAL_UART_DeInit(&huart2) != HAL_OK) return HAL_ERROR;
    huart2.Init.BaudRate = cfg->baudrate; huart2.Init.WordLength = cfg->wordlength;
    huart2.Init.StopBits = cfg->stopbits; huart2.Init.Parity = cfg->parity;
    if (HAL_UART_Init(&huart2) != HAL_OK) return HAL_ERROR;
    recover = 0;
    bsp_uart_set_response(NULL, 0);
    return start();
}
HAL_StatusTypeDef bsp_uart_send(uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;
    if (!len || len > COM_DATA_MAX || !data) return HAL_ERROR;
    status = HAL_UART_Transmit(&huart2, data, len, 500);
    if (status == HAL_OK) {
        ComEvent e = {.bus = COM_UART}; e.bus = COM_UART; e.kind = COM_EVENT_TX; e.port = 2; e.len = len;
        memcpy(e.data, data, len); com_event_post(&e);
    }
    return status;
}
static void publish(uint16_t begin, uint16_t end)
{
    uint16_t cursor;
    if (response_len) for (cursor = begin; cursor < end; ++cursor) {
        if (request_len <= COM_DATA_MAX) ++request_len;
        if (rx[cursor] == '\n') {
            if (request_len <= COM_DATA_MAX) {
                if (requests < 4) ++requests;
                else com_error_post_isr(COM_UART, 0x20000U);
            }
            request_len = 0;
        }
    }
    while (begin < end) {
        ComEvent e = {.bus = COM_UART};
        e.bus = COM_UART; e.kind = COM_EVENT_RX; e.port = 2;
        e.len = (unsigned)(end - begin) > COM_DATA_MAX ? COM_DATA_MAX : (unsigned)(end - begin);
        memcpy(e.data, &rx[begin], e.len); com_event_post_isr(&e); begin += e.len;
    }
}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *h, uint16_t size)
{
    if (h != &huart2) return;
    /* Sample the live DMA cursor: a delayed HT IRQ may arrive after a newer IDLE IRQ. */
    size = UART_DMA_SIZE - __HAL_DMA_GET_COUNTER(h->hdmarx);
    if (!size) size = UART_DMA_SIZE;
    if (size > UART_DMA_SIZE) return;
    /* HT/TC/IDLE have the same IRQ preemption priority; duplicate positions are ignored. */
    if (size < position) publish(position, UART_DMA_SIZE);
    if (size != position) publish(size < position ? 0 : position, size);
    position = size;
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *h)
{
    if (h == &huart2) {
        recover = 1;
        request_len = COM_DATA_MAX + 1; requests = 0;
        com_error_post_isr(COM_UART, h->ErrorCode);
    }
}
void bsp_uart_poll(void)
{
    if (recover) {
        recover = 0;
        if (HAL_UART_AbortReceive(&huart2) != HAL_OK || start() != HAL_OK) recover = 1;
    }
    {
        uint8_t send = 0;
        taskENTER_CRITICAL();
        if (requests && response_len && !recover) { --requests; send = response_len; }
        taskEXIT_CRITICAL();
        if (send) {
            HAL_StatusTypeDef status = bsp_uart_send(response, send);
            if (status != HAL_OK) {
                ComEvent e = {.bus = COM_UART}; e.kind = COM_EVENT_ERROR; e.code = status;
                com_event_post(&e);
            }
        }
    }
}
