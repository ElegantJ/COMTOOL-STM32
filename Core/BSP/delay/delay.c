#include "delay.h"


static uint32_t g_fac_us = 168;       /* us延时倍乘数 */

#if (OS_USED == 1)
#include "FreeRTOS.h"
#include "task.h"

/* 启用 DWT 计数器，用于在 RTOS 下的精确 us 延时（不中断 RTOS Tick） */
static inline void delay_dwt_prepare(void)
{
    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0U)
    {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    }
    if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0U)
    {
        DWT->CYCCNT = 0U;
        DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
    }
    g_fac_us = SystemCoreClock / 1000000U;
}
#endif

/**
 * @brief     延时nus
 * @note      无论是否使用OS, 都是用时钟摘取法来做us延时
 * @param     nus: 要延时的us数
 * @note      nus取值范围: 0 ~ (2^32 / fac_us) (fac_us一般等于系统主频, 自行套入计算)
 * @retval    无
 */
void delay_us(uint32_t nus)
{
#if (OS_USED == 1)                     /* 如果使用OS */
    if (nus == 0U) return;
    delay_dwt_prepare();
    uint32_t ticks = nus * g_fac_us;
    uint32_t start = DWT->CYCCNT;

    taskENTER_CRITICAL();   /* 禁止任务切换，并屏蔽到可配置的中断优先级 */
    while ((DWT->CYCCNT - start) < ticks) { }
    taskEXIT_CRITICAL();    /* 允许任务切换 */
//    g_fac_us = 1U;
//    uint32_t ticks = nus * g_fac_us;
//    uint32_t told = TIM7->CNT;
//    uint32_t tnow;
//    uint32_t tcnt = 0;
//    uint32_t reload = TIM7->ARR; /* 65535 */

//    while (1)
//    {
//        tnow = TIM7->CNT;

//        if (tnow != told)
//        {
//            /* TIM7 是向上计数 (CounterMode = Up) */
//            if (tnow > told)
//            {
//                tcnt += tnow - told;
//            }
//            else
//            {
//                /* 发生溢出: (ARR - told) + tnow + 1 */
//                tcnt += (reload - told) + tnow + 1U;
//            }

//            told = tnow; /* 【关键】必须更新参考点，才能使用 += 累加 */

//            if (tcnt >= ticks)
//            {
//                break;
//            }
//        }
//    }


#else

    uint32_t ticks;
    uint32_t told, tnow, tcnt = 0;
    uint32_t reload = SysTick->LOAD;        /* LOAD的值 */
    ticks = nus * g_fac_us;                 /* 需要的节拍数 */

    told = SysTick->VAL;                    /* 刚进入时的计数器值 */

    while (1)
    {
        tnow = SysTick->VAL;
        if (tnow != told)
        {
            if (tnow < told)
            {
                tcnt += told - tnow;        /* 这里注意一下SYSTICK是一个递减的计数器就可以了 */
            }
            else
            {
                tcnt += reload - tnow + told;
            }
            told = tnow;
            if (tcnt >= ticks)
            {
                break;                      /* 时间超过/等于要延迟的时间,则退出 */
            }
        }
    }

#endif

}

/**
 * @brief     延时nms
 * @param     nms: 要延时的ms数 (0< nms <= (2^32 / fac_us / 1000))(fac_us一般等于系统主频, 自行套入计算)
 * @retval    无
 */
void delay_ms(uint16_t nms)
{
    delay_us((uint32_t)(nms * 1000));                   /* 普通方式延时 */
}

/**
 * @brief       HAL库内部函数用到的延时
 * @note        HAL库的延时默认用Systick，如果我们没有开Systick的中断会导致调用这个延时后无法退出
 * @param       Delay : 要延时的毫秒数
 * @retval      None
 */
void HAL_Delay(uint32_t Delay)
{
     delay_ms(Delay);
}
