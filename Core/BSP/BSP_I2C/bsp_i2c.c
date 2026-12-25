#include "bsp_i2c.h"
#include "com_events.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
static uint8_t receive[I2C_REC_BUFF_SIZE + 2U], master_rx[I2C_REC_BUFF_SIZE], discard[2];
static uint8_t response[8], response_len = 8;
static I2C_Config_t active = {0x26, 0, 1};
static volatile uint8_t count, reading, writing, overflow, recover;
HAL_StatusTypeDef bsp_i2c_set_response(const uint8_t *data, uint16_t len)
{
    if (!active.mode || len > sizeof(response) || (!data && len)) return HAL_ERROR;
    taskENTER_CRITICAL();
    if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY) || writing || reading || recover) {
        taskEXIT_CRITICAL(); return HAL_BUSY;
    }
    memset(response, 0, sizeof(response));
    if (len) memcpy(response, data, len);
    response_len = len ? len : sizeof(response);
    taskEXIT_CRITICAL();
    return HAL_OK;
}
static void finish(void)
{
    /* HAL can drain RXNE/BTF at STOP without an RxCplt callback. Reserve two guard bytes. */
    if (writing) {
        uintptr_t cursor = (uintptr_t)hi2c1.pBuffPtr;
        uintptr_t base = (uintptr_t)receive;
        if (cursor >= base && cursor <= base + sizeof(receive)) {
            unsigned captured = (unsigned)(cursor - base);
            if (captured > I2C_REC_BUFF_SIZE) { captured = I2C_REC_BUFF_SIZE; overflow = 1; }
            if (captured > count) count = captured;
        } else if (cursor > (uintptr_t)discard && cursor <= (uintptr_t)discard + sizeof(discard)) overflow = 1;
    }
    if (writing && count) com_data_post_isr(COM_I2C, COM_EVENT_RX, receive, count);
    if (overflow) com_error_post_isr(COM_I2C, 0x10000U); /* application receive overflow */
    if (reading) {
        uint16_t sent = hi2c1.XferCount <= response_len ? response_len - hi2c1.XferCount : 0;
        if (sent) com_data_post_isr(COM_I2C, COM_EVENT_TX, response, sent);
    }
    writing = reading = count = overflow = 0;
}
HAL_StatusTypeDef bsp_i2c_configure(const I2C_Config_t *cfg)
{
    HAL_StatusTypeDef status;
    if (!cfg || cfg->mode > 1 || !cfg->len || cfg->len > I2C_REC_BUFF_SIZE ||
        (cfg->address & 1U) || cfg->address < 0x10 || cfg->address > 0xEE) return HAL_ERROR;
    /* Refuse a hot change during an externally clocked transaction. No infinite wait. */
    taskENTER_CRITICAL();
    if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY) || writing || reading) {
        taskEXIT_CRITICAL(); return HAL_BUSY;
    }
    HAL_NVIC_DisableIRQ(I2C1_EV_IRQn); HAL_NVIC_DisableIRQ(I2C1_ER_IRQn);
    __HAL_I2C_DISABLE(&hi2c1);
    taskEXIT_CRITICAL();
    if (HAL_I2C_DeInit(&hi2c1) != HAL_OK) return HAL_ERROR;
    hi2c1.Init.OwnAddress1 = cfg->address;
    status = HAL_I2C_Init(&hi2c1);
    if (status != HAL_OK) return status;
    active = *cfg; count = writing = reading = overflow = recover = 0;
    memset(response, 0, sizeof(response)); response_len = sizeof(response);
    if (active.mode) status = HAL_I2C_EnableListen_IT(&hi2c1);
    return status;
}
HAL_StatusTypeDef bsp_i2c_send(uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;
    if (active.mode || !data || len < 2 || data[0] > 1 || (data[1] & 1U) ||
        data[1] < 0x10 || data[1] > 0xEE) return HAL_ERROR;
    if (data[0] == 0) {
        if (len < 3) return HAL_ERROR;
        status = HAL_I2C_Master_Transmit(&hi2c1, data[1], data + 2, len - 2, 500);
        if (status == HAL_OK) com_data_post(COM_I2C, COM_EVENT_TX, data + 2, len - 2);
    } else {
        if (len != 2 || !active.len || active.len > sizeof(master_rx)) return HAL_ERROR;
        status = HAL_I2C_Master_Receive(&hi2c1, data[1], master_rx, active.len, 500);
        if (status == HAL_OK) com_data_post(COM_I2C, COM_EVENT_RX, master_rx, active.len);
    }
    return status;
}
void HAL_I2C_AddrCallback(I2C_HandleTypeDef *h, uint8_t direction, uint16_t address)
{
    HAL_StatusTypeDef status;
    (void)address;
    if (h != &hi2c1 || !active.mode) return;
    finish(); /* Also delimit a write followed by a repeated START. */
    if (direction == I2C_DIRECTION_TRANSMIT) {
        writing = 1;
        status = HAL_I2C_Slave_Seq_Receive_IT(h, receive, 1, I2C_FIRST_FRAME);
    } else {
        reading = 1;
        status = HAL_I2C_Slave_Seq_Transmit_IT(h, response, response_len, I2C_FIRST_AND_LAST_FRAME);
    }
    if (status != HAL_OK) { recover = 1; com_error_post_isr(COM_I2C, status); }
}
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *h)
{
    uint8_t *next;
    if (h != &hi2c1 || !writing) return;
    if (count < I2C_REC_BUFF_SIZE) ++count; else overflow = 1;
    /* STOP may deliver the final byte here. Leave LISTEN intact for HAL's STOP handler. */
    if (!__HAL_I2C_GET_FLAG(h, I2C_FLAG_BUSY)) return;
    next = count < I2C_REC_BUFF_SIZE ? &receive[count] : discard;
    if (HAL_I2C_Slave_Seq_Receive_IT(h, next, 1, I2C_NEXT_FRAME) != HAL_OK) recover = 1;
}
void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *h)
{
    if (h != &hi2c1) return;
    finish();
    if (active.mode && HAL_I2C_EnableListen_IT(h) != HAL_OK) recover = 1;
}
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *h)
{
    if (h != &hi2c1) return;
    /* AF also marks STOP with an unfilled next-byte receive slot in this HAL. */
    if (h->ErrorCode != HAL_I2C_ERROR_AF || (!reading && !writing)) com_error_post_isr(COM_I2C, h->ErrorCode);
    finish(); recover = active.mode;
}
void bsp_i2c_poll(void)
{
    if (recover && !__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
        recover = 0;
        /* BERR/OVR can leave LISTEN state with interrupt sources disabled. */
        if (HAL_I2C_GetState(&hi2c1) == HAL_I2C_STATE_LISTEN) HAL_I2C_DisableListen_IT(&hi2c1);
        if (HAL_I2C_GetState(&hi2c1) != HAL_I2C_STATE_READY ||
            HAL_I2C_EnableListen_IT(&hi2c1) != HAL_OK) recover = 1;
    }
}
