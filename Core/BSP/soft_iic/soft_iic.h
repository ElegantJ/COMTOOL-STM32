#ifndef __SOFT_IIC_H_
#define __SOFT_IIC_H_

#include "main.h"
#include "./delay/delay.h"

typedef struct
{
    GPIO_TypeDef* IIC_SCL_GPIO_Port;
    GPIO_TypeDef* IIC_SDA_GPIO_Port;
    uint16_t      IIC_SCL_Pin;
    uint16_t      IIC_SDA_Pin;
    void (* delay) (void) ;
    //uint32_t      delay;
}L_IIC_TypeDef;

/* SCL and SDA pin define */
#define SCL_GPIO_Port   GPIOB
#define SCL_Pin         GPIO_PIN_8

#define SDA_GPIO_Port   GPIOB
#define SDA_Pin         GPIO_PIN_9




void iic_start(L_IIC_TypeDef* IIC );
void iic_end(L_IIC_TypeDef* IIC );
void iic_write(L_IIC_TypeDef* IIC ,uint8_t data);
uint8_t iic_read(L_IIC_TypeDef* IIC ,uint8_t ack);
void iic_ack(L_IIC_TypeDef* IIC );
void iic_nack(L_IIC_TypeDef* IIC );
uint8_t iic_wait_ack(L_IIC_TypeDef* IIC );


#endif
