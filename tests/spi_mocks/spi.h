#ifndef MOCK_SPI_H
#define MOCK_SPI_H
#include <stdint.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {uint32_t CR1;} SPI_TypeDef;
typedef struct {uint32_t counter;} DMA_HandleTypeDef;
typedef struct {uint32_t Mode,CLKPolarity,CLKPhase,DataSize,BaudRatePrescaler,NSS;} SPI_InitTypeDef;
typedef struct {SPI_TypeDef *Instance;SPI_InitTypeDef Init;DMA_HandleTypeDef *hdmarx;uint32_t ErrorCode;} SPI_HandleTypeDef;
typedef struct {uint32_t Pin,Speed,Pull,Mode;} GPIO_InitTypeDef;
extern SPI_HandleTypeDef hspi1;
#define HAL_SPI_ERROR_NONE 0
#define SPI_MODE_MASTER 1
#define SPI_MODE_SLAVE 0
#define SPI_DATASIZE_8BIT 8
#define SPI_BAUDRATEPRESCALER_256 256
#define SPI_POLARITY_LOW 0
#define SPI_POLARITY_HIGH 2
#define SPI_PHASE_1EDGE 0
#define SPI_PHASE_2EDGE 1
#define SPI_NSS_SOFT 1
#define SPI_CR1_SSI 0x100
#define GPIO_PIN_4 16
#define GPIOA 1
#define GPIO_PIN_RESET 0
#define GPIO_PIN_SET 1
#define GPIO_SPEED_FREQ_HIGH 2
#define GPIO_PULLUP 1
#define GPIO_MODE_OUTPUT_PP 1
#define GPIO_MODE_IT_RISING_FALLING 2
#define EXTI4_IRQn 4
#define SET_BIT(r,b) ((r)|=(b))
#define CLEAR_BIT(r,b) ((r)&=~(b))
#define __HAL_DMA_GET_COUNTER(h) ((h)->counter)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_GPIO_EXTI_CLEAR_IT(x) ((void)(x))
void HAL_GPIO_EXTI_IRQHandler(int);
int HAL_GPIO_ReadPin(int,int);
void HAL_GPIO_WritePin(int,int,int);
void HAL_GPIO_Init(int,GPIO_InitTypeDef *);
void HAL_NVIC_DisableIRQ(int);
void HAL_NVIC_EnableIRQ(int);
void HAL_NVIC_ClearPendingIRQ(int);
void HAL_NVIC_SetPriority(int,int,int);
HAL_StatusTypeDef HAL_SPI_TransmitReceive_DMA(SPI_HandleTypeDef *,uint8_t *,uint8_t *,uint16_t);
HAL_StatusTypeDef HAL_SPI_TransmitReceive(SPI_HandleTypeDef *,uint8_t *,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_SPI_Abort_IT(SPI_HandleTypeDef *);
HAL_StatusTypeDef HAL_SPI_Abort(SPI_HandleTypeDef *);
HAL_StatusTypeDef HAL_SPI_DeInit(SPI_HandleTypeDef *);
HAL_StatusTypeDef HAL_SPI_Init(SPI_HandleTypeDef *);
#endif
