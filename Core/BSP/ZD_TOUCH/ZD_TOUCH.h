#ifndef __ZD_TOUCH_H_
#define __ZD_TOUCH_H_

#include "./soft_iic/soft_iic.h"
#include "./LCD/ZD_LCD.h"

/******************************************************************************************/
/* GT9XXX INT 和 RST 引脚 定义 */

#define GT9XXX_RST_GPIO_Port            GPIOC
#define GT9XXX_RST_GPIO_Pin             GPIO_PIN_13
#define GT9XXX_RST_CLK_Enable           do{ __HAL_RCC_GPIOC_CLK_ENABLE(); }while(0)


#define GT9XXX_INT_GPIO_Port            GPIOB
#define GT9XXX_INT_GPIO_Pin             GPIO_PIN_1
#define GT9XXX_INT_CLK_Enable           do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

/******************************************************************************************/
/* GT9XXX IIC 定义 */
#define GT9XXX_IIC_SCL_GPIO_Port        GPIOB
#define GT9XXX_IIC_SCL_GPIO_Pin         GPIO_PIN_0
#define GT9XXX_IIC_SCL_CLK_Enable       do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)


#define GT9XXX_IIC_SDA_GPIO_Port        GPIOF
#define GT9XXX_IIC_SDA_GPIO_Pin         GPIO_PIN_11
#define GT9XXX_IIC_SDA_CLK_Enable       do{ __HAL_RCC_GPIOF_CLK_ENABLE(); }while(0)


/******************************************************************************************/

#define GT9XXX_RST(x)     do{ x ? \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_Port, GT9XXX_RST_GPIO_Pin, GPIO_PIN_SET) : \
                              HAL_GPIO_WritePin(GT9XXX_RST_GPIO_Port, GT9XXX_RST_GPIO_Pin, GPIO_PIN_RESET); \
                          }while(0)       /* 复位引脚 */

#define GT9XXX_INT        HAL_GPIO_ReadPin(GT9XXX_INT_GPIO_Port, GT9XXX_INT_GPIO_Pin)     /* 读取做的引脚 */


/* IIC读写命令 */
#define GT9XXX_CMD_WR       0X28        /* 写命令 */
#define GT9XXX_CMD_RD       0X29        /* 读命令 */

#define TOUCH_CNT 5
#define TP_PRES_DOWN    0x8000  /* 触屏被按下 */
#define TP_CATH_PRES    0x4000  /* 有按键按下了 */

/* GT9XXX 部分寄存器定义  */
#define GT9XXX_CTRL_REG     0X8040      /* GT9XXX控制寄存器 */
#define GT9XXX_CFGS_REG     0X8047      /* GT9XXX配置起始地址寄存器 */
#define GT9XXX_CHECK_REG    0X80FF      /* GT9XXX校验和寄存器 */
#define GT9XXX_PID_REG      0X8140      /* GT9XXX产品ID寄存器 */

#define GT9XXX_GSTID_REG    0X814E      /* GT9XXX当前检测到的触摸情况 */
#define GT9XXX_TP1_REG      0X8150      /* 第一个触摸点数据地址 */
#define GT9XXX_TP2_REG      0X8158      /* 第二个触摸点数据地址 */
#define GT9XXX_TP3_REG      0X8160      /* 第三个触摸点数据地址 */
#define GT9XXX_TP4_REG      0X8168      /* 第四个触摸点数据地址 */
#define GT9XXX_TP5_REG      0X8170      /* 第五个触摸点数据地址 */
#define GT9XXX_TP6_REG      0X8178      /* 第六个触摸点数据地址 */
#define GT9XXX_TP7_REG      0X8180      /* 第七个触摸点数据地址 */
#define GT9XXX_TP8_REG      0X8188      /* 第八个触摸点数据地址 */
#define GT9XXX_TP9_REG      0X8190      /* 第九个触摸点数据地址 */
#define GT9XXX_TP10_REG     0X8198      /* 第十个触摸点数据地址 */


/* 触摸屏控制器 */
typedef struct
{
    uint16_t x[TOUCH_CNT];   /* 当前坐标 */
    uint16_t y[TOUCH_CNT];   /* 电容屏有最多10组坐标,电阻屏则用x[0],y[0]代表:此次扫描时,触屏的坐标,用
                                 * x[9],y[9]存储第一次按下时的坐标.
                                 */

    uint16_t sta;               /* 笔的状态
                                 * b15:按下1/松开0;
                                 * b14:0,没有按键按下;1,有按键按下.
                                 * b13~b10:保留
                                 * b9~b0:电容触摸屏按下的点数(0,表示未按下,1表示按下)
                                 */
    /* 新增的参数,当触摸屏的左右上下完全颠倒时需要用到.
     * b0:0, 竖屏(适合左右为X坐标,上下为Y坐标的TP)
     *    1, 横屏(适合左右为Y坐标,上下为X坐标的TP)
     * b1~6: 保留.
     * b7:0, 电阻屏
     *    1, 电容屏
     */
    uint8_t touchtype;
} _tp_dev;

extern _tp_dev tp_dev;

uint8_t touch_init(void);
uint8_t touch_scan(uint8_t mode);


#endif
