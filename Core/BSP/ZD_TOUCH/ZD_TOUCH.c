#include "ZD_TOUCH.h"

static void touch_delay(void)
{
    delay_us(1);
}


L_IIC_TypeDef IIC_Touch =
{
    .IIC_SCL_GPIO_Port = GPIOB ,
    .IIC_SCL_Pin       = GPIO_PIN_0 ,
    .IIC_SDA_GPIO_Port = GPIOF ,
    .IIC_SDA_Pin       = GPIO_PIN_11,
    .delay             = touch_delay,
};

_tp_dev tp_dev =
{
    0
};


uint8_t gt9xxx_wr_reg(uint16_t reg,uint8_t* buf,uint8_t len)
{
    uint8_t i ;
    uint8_t ret = 0;

    iic_start(&IIC_Touch);
    iic_write(&IIC_Touch,GT9XXX_CMD_WR);
    iic_wait_ack(&IIC_Touch);
    iic_write(&IIC_Touch,reg >> 8);
    iic_wait_ack(&IIC_Touch);
    iic_write(&IIC_Touch,reg & 0xFF);
    iic_wait_ack(&IIC_Touch);

    for(i = 0 ; i < len ; i++)
    {
        iic_write(&IIC_Touch,buf[i]);
        ret = iic_wait_ack(&IIC_Touch);

        if(ret)
        {
            break;
        }
    }

    iic_end(&IIC_Touch);
    return ret;
}


void gt9xxx_rd_reg(uint16_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i ;

    iic_start(&IIC_Touch);
    iic_write(&IIC_Touch,GT9XXX_CMD_WR);
    iic_wait_ack(&IIC_Touch);
    iic_write(&IIC_Touch,reg >> 8);
    iic_wait_ack(&IIC_Touch);
    iic_write(&IIC_Touch,reg & 0xFF);
    iic_wait_ack(&IIC_Touch);
    iic_start(&IIC_Touch);
    iic_write(&IIC_Touch,GT9XXX_CMD_RD);
    iic_wait_ack(&IIC_Touch);

     for(i = 0 ; i < len ; i++)
    {
        buf[i] = iic_read(&IIC_Touch,(i == (len-1) ? 0 : 1) );
    }

    iic_end(&IIC_Touch);
}


uint8_t touch_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GT9XXX_INT_CLK_Enable;
    GT9XXX_RST_CLK_Enable;
    GT9XXX_IIC_SCL_CLK_Enable;
    GT9XXX_IIC_SDA_CLK_Enable;

    HAL_GPIO_WritePin(GT9XXX_RST_GPIO_Port, GT9XXX_RST_GPIO_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GT9XXX_INT_GPIO_Port, GT9XXX_INT_GPIO_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GT9XXX_IIC_SCL_GPIO_Port, GT9XXX_IIC_SCL_GPIO_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GT9XXX_IIC_SDA_GPIO_Port, GT9XXX_IIC_SDA_GPIO_Pin, GPIO_PIN_SET);

    GPIO_InitStruct.Pin = GT9XXX_RST_GPIO_Pin ;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GT9XXX_RST_GPIO_Port,&GPIO_InitStruct);

    GPIO_InitStruct.Pin = GT9XXX_INT_GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT ;
    HAL_GPIO_Init(GT9XXX_INT_GPIO_Port,&GPIO_InitStruct);

    GPIO_InitStruct.Pin = GT9XXX_IIC_SCL_GPIO_Pin ;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(GT9XXX_IIC_SCL_GPIO_Port,&GPIO_InitStruct);

    GPIO_InitStruct.Pin = GT9XXX_IIC_SDA_GPIO_Pin ;
    HAL_GPIO_Init(GT9XXX_IIC_SDA_GPIO_Port,&GPIO_InitStruct);


    uint8_t temp[5];
    GT9XXX_RST(0);
    delay_ms(10);
    GT9XXX_RST(1);
    delay_ms(10);

    delay_ms(100);
    gt9xxx_rd_reg(GT9XXX_PID_REG, temp, 4);
    temp[4] = 0;

    temp[0] = 0X02;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1);

    delay_ms(10);

    temp[0] = 0X00;
    gt9xxx_wr_reg(GT9XXX_CTRL_REG, temp, 1);

    tp_dev.touchtype |= lcd_dev.dir & 0X01;
    tp_dev.touchtype |= 0X80;

    return 0;
}


const uint16_t GT9XXX_TPX_TBL[10] =
{
    GT9XXX_TP1_REG, GT9XXX_TP2_REG, GT9XXX_TP3_REG, GT9XXX_TP4_REG, GT9XXX_TP5_REG,
    GT9XXX_TP6_REG, GT9XXX_TP7_REG, GT9XXX_TP8_REG, GT9XXX_TP9_REG, GT9XXX_TP10_REG,
};


uint8_t touch_scan(uint8_t mode)
{
    uint8_t buf[4];
    uint8_t i = 0;
    uint8_t res = 0;
    uint16_t temp;
    uint16_t tempsta;
    static uint8_t t = 0;
    t++;

    if ((t % 10) == 0 || t < 10)
    {
        gt9xxx_rd_reg(GT9XXX_GSTID_REG, &mode, 1);

        if ((mode & 0X80) && ((mode & 0XF) <= TOUCH_CNT))
        {
            i = 0;
            gt9xxx_wr_reg(GT9XXX_GSTID_REG, &i, 1);
        }

        if ((mode & 0XF) && ((mode & 0XF) <= TOUCH_CNT))
        {
            temp = 0XFFFF << (mode & 0XF);
            tempsta = tp_dev.sta;
            tp_dev.sta = (~temp) | TP_PRES_DOWN | TP_CATH_PRES;
            tp_dev.x[TOUCH_CNT - 1] = tp_dev.x[0];
            tp_dev.y[TOUCH_CNT - 1] = tp_dev.y[0];

            for (i = 0; i < TOUCH_CNT; i++)
            {
                if (tp_dev.sta & (1 << i))
                {
                    gt9xxx_rd_reg(GT9XXX_TPX_TBL[i], buf, 4);

                    if (tp_dev.touchtype & 0X01)
                    {
                        tp_dev.x[i] = lcd_dev.width - (((uint16_t)buf[3] << 8) + buf[2]);
                        tp_dev.y[i] = ((uint16_t)buf[1] << 8) + buf[0];
                    }
                    else
                    {
                        tp_dev.x[i] = ((uint16_t)buf[1] << 8) + buf[0];
                        tp_dev.y[i] = ((uint16_t)buf[3] << 8) + buf[2];
                    }

                }
            }

            res = 1;

            if (tp_dev.x[0] > lcd_dev.width || tp_dev.y[0] > lcd_dev.height)
            {
                if ((mode & 0XF) > 1)
                {
                    tp_dev.x[0] = tp_dev.x[1];
                    tp_dev.y[0] = tp_dev.y[1];
                    t = 0;
                }
                else
                {
                    tp_dev.x[0] = tp_dev.x[TOUCH_CNT - 1];
                    tp_dev.y[0] = tp_dev.y[TOUCH_CNT - 1];
                    mode = 0X80;
                    tp_dev.sta = tempsta;
                }
            }
            else
            {
                t = 0;
            }
        }
    }

    if ((mode & 0X8F) == 0X80)
    {
        if (tp_dev.sta & TP_PRES_DOWN)
        {
            tp_dev.sta &= ~TP_PRES_DOWN;
        }
        else
        {
            tp_dev.x[0] = 0xffff;
            tp_dev.y[0] = 0xffff;
            tp_dev.sta &= 0XE000;
        }
    }

    if (t > 240)t = 10;

    return res;
}
