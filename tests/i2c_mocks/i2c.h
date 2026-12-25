#ifndef MOCK_I2C_H
#define MOCK_I2C_H
#include <stdint.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {struct {uint32_t OwnAddress1;} Init;uint16_t XferCount;uint32_t ErrorCode,State,busy;uint8_t *pBuffPtr;} I2C_HandleTypeDef;
extern I2C_HandleTypeDef hi2c1;
#define I2C_FLAG_BUSY 1
#define I2C1_EV_IRQn 1
#define I2C1_ER_IRQn 2
#define I2C_DIRECTION_TRANSMIT 0
#define I2C_FIRST_FRAME 1
#define I2C_NEXT_FRAME 2
#define I2C_FIRST_AND_LAST_FRAME 3
#define HAL_I2C_ERROR_AF 4
#define HAL_I2C_STATE_READY 0
#define HAL_I2C_STATE_LISTEN 1
#define __HAL_I2C_GET_FLAG(h,f) ((h)->busy)
#define __HAL_I2C_DISABLE(h) ((void)(h))
void HAL_NVIC_DisableIRQ(int);
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *);
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *);
HAL_StatusTypeDef HAL_I2C_EnableListen_IT(I2C_HandleTypeDef *);
HAL_StatusTypeDef HAL_I2C_DisableListen_IT(I2C_HandleTypeDef *);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *,uint16_t,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *,uint16_t,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_I2C_Slave_Seq_Receive_IT(I2C_HandleTypeDef *,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_I2C_Slave_Seq_Transmit_IT(I2C_HandleTypeDef *,uint8_t *,uint16_t,uint32_t);
uint32_t HAL_I2C_GetState(I2C_HandleTypeDef *);
#endif
