#ifndef MOCK_USART_H
#define MOCK_USART_H
#include <stdint.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {uint16_t counter;} DMA_HandleTypeDef;
typedef struct {uint32_t BaudRate,WordLength,StopBits,Parity;} UART_InitTypeDef;
typedef struct {UART_InitTypeDef Init; uint32_t ErrorCode; DMA_HandleTypeDef *hdmarx;} UART_HandleTypeDef;
extern UART_HandleTypeDef huart1,huart2;
#define UART_WORDLENGTH_8B 0
#define UART_WORDLENGTH_9B 1
#define UART_STOPBITS_1 0
#define UART_STOPBITS_2 1
#define UART_PARITY_NONE 0
#define UART_PARITY_ODD 1
#define UART_PARITY_EVEN 2
#define __HAL_DMA_GET_COUNTER(dma) ((dma)->counter)
HAL_StatusTypeDef HAL_UARTEx_ReceiveToIdle_DMA(UART_HandleTypeDef *,uint8_t *,uint16_t);
HAL_StatusTypeDef HAL_UART_Abort(UART_HandleTypeDef *);
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *);
HAL_StatusTypeDef HAL_UART_DeInit(UART_HandleTypeDef *);
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *,uint8_t *,uint16_t,uint32_t);
#endif
