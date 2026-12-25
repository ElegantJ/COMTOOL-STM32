#ifndef BSP_USART_H
#define BSP_USART_H
#include "usart.h"
#include "com_types.h"
#define RX_SIZE COM_DATA_MAX
HAL_StatusTypeDef bsp_uart_start(void);
HAL_StatusTypeDef bsp_uart_configure(const UART_Config_t *config);
HAL_StatusTypeDef bsp_uart_send(uint8_t *data, uint16_t len);
void bsp_uart_poll(void);
/* USART2 responder: one LF-terminated request (1..64 B) triggers a response.
 * len=0 disarms. DMA segments are NOT request boundaries. */
HAL_StatusTypeDef bsp_uart_set_response(const uint8_t *data, uint16_t len);
#endif
