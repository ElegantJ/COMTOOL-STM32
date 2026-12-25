#include "bsp_spi.h"
#include "com_events.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
static uint8_t receive[SPI_BUFFER_SIZE], master_rx[SPI_BUFFER_SIZE];
static uint8_t response[SPI_BUFFER_SIZE];
static volatile uint8_t state, full, failed, received;
static uint8_t ready;
HAL_StatusTypeDef bsp_spi_set_response(const uint8_t *data, uint16_t len)
{
    if (!ready || hspi1.Init.Mode != SPI_MODE_SLAVE || len > sizeof(response) || (!data && len)) return HAL_ERROR;
    taskENTER_CRITICAL();
    if (state || HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET) {
        taskEXIT_CRITICAL(); return HAL_BUSY;
    }
    memset(response, 0, sizeof(response));
    if (len) memcpy(response, data, len);
    taskEXIT_CRITICAL();
    return HAL_OK;
}
/* state: 0 idle, 1 selected, 2 asynchronous abort pending, 3 task recovery needed */
static void finish(void)
{
    SET_BIT(hspi1.Instance->CR1, SPI_CR1_SSI);
    if (!failed && received) {
        com_data_post_isr(COM_SPI, COM_EVENT_RX, receive, received);
        com_data_post_isr(COM_SPI, COM_EVENT_TX, response, received);
    }
    state = 0;
}
void EXTI4_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin != GPIO_PIN_4 || !ready || hspi1.Init.Mode != SPI_MODE_SLAVE) return;
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET) {
        if (state) { com_error_post_isr(COM_SPI, HAL_BUSY); return; }
        full = failed = received = 0; state = 1;
        CLEAR_BIT(hspi1.Instance->CR1, SPI_CR1_SSI);
        if (HAL_SPI_TransmitReceive_DMA(&hspi1, response, receive, SPI_BUFFER_SIZE) != HAL_OK) {
            failed = 1; state = 3; com_error_post_isr(COM_SPI, HAL_ERROR);
        }
    } else if (state == 1) {
        /* Capture NDTR before HAL abort can alter the DMA state. */
        received = full ? SPI_BUFFER_SIZE : SPI_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(hspi1.hdmarx);
        if (received > SPI_BUFFER_SIZE) received = SPI_BUFFER_SIZE;
        state = 2;
        if (HAL_SPI_Abort_IT(&hspi1) != HAL_OK) { state = 3; failed = 1; }
    }
}
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *h)
{ if (h == &hspi1 && h->Init.Mode == SPI_MODE_SLAVE) full = 1; }
void HAL_SPI_AbortCpltCallback(SPI_HandleTypeDef *h)
{
    if (h == &hspi1 && state == 2) {
        if (h->ErrorCode != HAL_SPI_ERROR_NONE) {
            failed = 1; state = 3; com_error_post_isr(COM_SPI, h->ErrorCode);
        } else finish();
    }
}
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *h)
{
    if (h == &hspi1) { failed = 1; state = 3; com_error_post_isr(COM_SPI, h->ErrorCode); }
}
void bsp_spi_poll(void)
{
    if (state == 3 && HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_SET) {
        HAL_NVIC_DisableIRQ(EXTI4_IRQn);
        if (HAL_SPI_Abort(&hspi1) == HAL_OK) { SET_BIT(hspi1.Instance->CR1, SPI_CR1_SSI); state = 0; }
        HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    }
}
HAL_StatusTypeDef bsp_spi_configure(const SPI_Config_t *cfg)
{
    GPIO_InitTypeDef gpio = {0};
    if (!cfg || (cfg->mode != SPI_MODE_MASTER && cfg->mode != SPI_MODE_SLAVE) ||
        cfg->dataSize != SPI_DATASIZE_8BIT || cfg->baudrate != SPI_BAUDRATEPRESCALER_256 ||
        (cfg->cpol != SPI_POLARITY_LOW && cfg->cpol != SPI_POLARITY_HIGH) ||
        (cfg->cpha != SPI_PHASE_1EDGE && cfg->cpha != SPI_PHASE_2EDGE)) return HAL_ERROR;
    taskENTER_CRITICAL();
    if (state || (ready && hspi1.Init.Mode == SPI_MODE_SLAVE &&
        HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET)) {
        taskEXIT_CRITICAL(); return HAL_BUSY;
    }
    HAL_NVIC_DisableIRQ(EXTI4_IRQn); ready = 0;
    taskEXIT_CRITICAL();
    if (HAL_SPI_Abort(&hspi1) != HAL_OK || HAL_SPI_DeInit(&hspi1) != HAL_OK) return HAL_ERROR;
    hspi1.Init.Mode = cfg->mode; hspi1.Init.CLKPolarity = cfg->cpol; hspi1.Init.CLKPhase = cfg->cpha;
    hspi1.Init.DataSize = cfg->dataSize; hspi1.Init.BaudRatePrescaler = cfg->baudrate;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) return HAL_ERROR;
    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_4; gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Pull = GPIO_PULLUP;
    gpio.Mode = cfg->mode == SPI_MODE_MASTER ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_IT_RISING_FALLING;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_GPIO_Init(GPIOA, &gpio);
    SET_BIT(hspi1.Instance->CR1, SPI_CR1_SSI);
    memset(response, 0, sizeof(response));
    state = full = failed = 0; ready = 1;
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_4); HAL_NVIC_ClearPendingIRQ(EXTI4_IRQn);
    if (cfg->mode == SPI_MODE_SLAVE) {
        HAL_NVIC_SetPriority(EXTI4_IRQn, 5, 0); HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    }
    return HAL_OK;
}
HAL_StatusTypeDef bsp_spi_send(uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;
    if (!ready || hspi1.Init.Mode != SPI_MODE_MASTER || !data || !len || len > SPI_BUFFER_SIZE) return HAL_ERROR;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    /* Preserve the existing slave EXTI/DMA setup allowance. */
    vTaskDelay(pdMS_TO_TICKS(2));
    status = HAL_SPI_TransmitReceive(&hspi1, data, master_rx, len, 100);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    if (status == HAL_OK) {
        com_data_post(COM_SPI, COM_EVENT_TX, data, len);
        com_data_post(COM_SPI, COM_EVENT_RX, master_rx, len);
    }
    return status;
}
