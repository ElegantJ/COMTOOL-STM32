#include "soft_iic.h"


void iic_sda(L_IIC_TypeDef* IIC , uint8_t state)
{
    if(state)
        HAL_GPIO_WritePin(IIC->IIC_SDA_GPIO_Port,IIC->IIC_SDA_Pin,GPIO_PIN_SET);
    else
        HAL_GPIO_WritePin(IIC->IIC_SDA_GPIO_Port,IIC->IIC_SDA_Pin,GPIO_PIN_RESET);
}

void iic_scl(L_IIC_TypeDef* IIC , uint8_t state)
{
    if(state)
        HAL_GPIO_WritePin(IIC->IIC_SCL_GPIO_Port,IIC->IIC_SCL_Pin,GPIO_PIN_SET);
    else
        HAL_GPIO_WritePin(IIC->IIC_SCL_GPIO_Port,IIC->IIC_SCL_Pin,GPIO_PIN_RESET);
}

uint8_t iic_read_sda(L_IIC_TypeDef* IIC)
{
    return HAL_GPIO_ReadPin(IIC->IIC_SDA_GPIO_Port,IIC->IIC_SDA_Pin);
}

/**
  * @brief      产生IIC起始信号
  * @param        无
  * @retval       无
  */
void iic_start(L_IIC_TypeDef* IIC)
{
    iic_sda(IIC ,1);
    iic_scl(IIC ,1);
    IIC->delay();
    iic_sda(IIC ,0);
    IIC->delay();
    iic_scl(IIC ,0);
    IIC->delay();
}

/**
 * @brief      产生IIC停止信号
 * @param        无
 * @retval       无
 */
void iic_end(L_IIC_TypeDef* IIC)
{
    iic_sda(IIC ,0);
    IIC->delay();
    iic_scl(IIC ,1);
    IIC->delay();
    iic_sda(IIC ,1);
    IIC->delay();
}

/**
 * @brief     IIC发送一个字节
 * @param     data: 要发送的数据
 * @retval    无
 */
void iic_write(L_IIC_TypeDef* IIC,uint8_t data)
{
    uint8_t i ;
    for(i = 0 ; i < 8 ; i++)
    {
        iic_sda(IIC,( data & 0x80 ) >> 7);
        IIC->delay();
        iic_scl(IIC ,1);
        IIC->delay();
        iic_scl(IIC ,0);
        data <<= 1;
        IIC->delay();
    }
    iic_sda(IIC ,1); // release the SDA , wait slave's ack
}

/**
  * @brief      IIC读取一个字节
  * @param      ack:  ack=1时，发送ack; ack=0时，发送nack
  * @retval     接收到的数据
  */
uint8_t iic_read(L_IIC_TypeDef* IIC,uint8_t ack)
{
    uint8_t data = 0;
    for(uint8_t i = 0 ; i < 8 ; i++ )
    {
        data <<= 1 ;
        iic_scl(IIC ,1);
        IIC->delay();

        if(iic_read_sda(IIC))
        {
            data++;
        }

        iic_scl(IIC ,0);
        IIC->delay();
    }

    if(!ack)
    {
        iic_nack(IIC);
    }
    else
    {
        iic_ack(IIC);
    }

    return data;
}

/**
 * @brief       产生ACK应答
 * @param        无
 * @retval       无
 */
void iic_ack(L_IIC_TypeDef* IIC)
{
    iic_sda(IIC ,0);
    IIC->delay();
    iic_scl(IIC ,1);
    IIC->delay();
    iic_scl(IIC ,0);
    IIC->delay();
    iic_sda(IIC ,1);     //if reply is ack , need to release the SDA to the salve
    IIC->delay();
}

/**
 * @brief     不产生ACK应答
 * @param        无
 * @retval       无
 */
void iic_nack(L_IIC_TypeDef* IIC)
{
    iic_sda(IIC ,1);
    IIC->delay();
    iic_scl(IIC ,1);
    IIC->delay();
    iic_scl(IIC ,0);
    IIC->delay();//if reply is nack , need to occupe the SDA
}

/**
  * @brief      等待应答信号到来
  * @param     无
  * @retval       1，接收应答失败
  *               0，接收应答成功
  */
uint8_t iic_wait_ack(L_IIC_TypeDef* IIC)
{
    uint8_t waittime = 0;

    iic_sda(IIC ,1);
    IIC->delay();

    iic_scl(IIC ,1);
    IIC->delay();

    while(iic_read_sda(IIC))
    {
        waittime++;
        if(waittime > 250)
        {
            iic_scl(IIC ,0);
            IIC->delay();
            iic_end(IIC);
            return 1;
        }
    }

    iic_scl(IIC ,0);
    IIC->delay();

    return 0;
}
