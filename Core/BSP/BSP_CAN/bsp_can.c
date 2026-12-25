#include "bsp_can.h"
#include "com_events.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
/* Board1 schematic: U1 PA11/PA12 -> U7 TJA1050 RXD/TXD, S tied to GND. */
static CAN_HandleTypeDef can;
static CAN_Config_t active;
static uint8_t ready;
static void can_irq_enable(void)
{
    HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 5, 0);
    HAL_NVIC_SetPriority(CAN1_SCE_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
    HAL_NVIC_EnableIRQ(CAN1_SCE_IRQn);
}
void HAL_CAN_MspInit(CAN_HandleTypeDef *handle)
{
    GPIO_InitTypeDef gpio = {0};
    if (handle->Instance != CAN1) return;
    __HAL_RCC_CAN1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_AF_PP; gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH; gpio.Alternate = GPIO_AF9_CAN1;
    HAL_GPIO_Init(GPIOA, &gpio);
}
HAL_StatusTypeDef bsp_can_configure(const CAN_Config_t *cfg)
{
    CAN_FilterTypeDef filter = {0};
    uint32_t clock = HAL_RCC_GetPCLK1Freq();
    uint32_t divisor;
    HAL_StatusTypeDef status;
    if (!cfg || cfg->extended > 1 || cfg->remote > 1 ||
        cfg->id > (cfg->extended ? 0x1FFFFFFFU : 0x7FFU)) return HAL_ERROR;
    switch (cfg->baudrate) {
    case 50000: case 100000: case 125000: case 250000: case 500000: case 1000000: break;
    default: return HAL_ERROR;
    }
    if (cfg->mode != CAN_MODE_NORMAL && cfg->mode != CAN_MODE_LOOPBACK &&
        cfg->mode != CAN_MODE_SILENT && cfg->mode != CAN_MODE_SILENT_LOOPBACK) return HAL_ERROR;
    divisor = cfg->baudrate * 21U;
    if (clock % divisor || clock / divisor < 1 || clock / divisor > 1024) return HAL_ERROR;
    HAL_NVIC_DisableIRQ(CAN1_RX0_IRQn); HAL_NVIC_DisableIRQ(CAN1_SCE_IRQn);
    ready = 0;
    if (can.Instance) {
        if (can.State == HAL_CAN_STATE_LISTENING && HAL_CAN_Stop(&can) != HAL_OK) return HAL_ERROR;
        if (HAL_CAN_DeInit(&can) != HAL_OK) return HAL_ERROR;
    }
    can.Instance = CAN1;
    can.Init.Prescaler = clock / divisor;
    can.Init.Mode = cfg->mode;
    /* 1 + 16 + 4 = 21 TQ; sample point 80.95%, clock from APB1 (not timer clock). */
    can.Init.SyncJumpWidth = CAN_SJW_1TQ;
    can.Init.TimeSeg1 = CAN_BS1_16TQ; can.Init.TimeSeg2 = CAN_BS2_4TQ;
    can.Init.TimeTriggeredMode = DISABLE;
    can.Init.AutoBusOff = ENABLE; can.Init.AutoWakeUp = DISABLE;
    can.Init.AutoRetransmission = ENABLE;
    can.Init.ReceiveFifoLocked = ENABLE; can.Init.TransmitFifoPriority = ENABLE;
    status = HAL_CAN_Init(&can);
    if (status != HAL_OK) return status;
    filter.FilterBank = 0; filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation = ENABLE; filter.SlaveStartFilterBank = 14;
    /* Zero ID/mask accepts all IDs; configured ID is transmit ID, not a receive filter. */
    if (HAL_CAN_ConfigFilter(&can, &filter) != HAL_OK || HAL_CAN_Start(&can) != HAL_OK) return HAL_ERROR;
    if (HAL_CAN_ActivateNotification(&can, CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_RX_FIFO0_OVERRUN |
        CAN_IT_BUSOFF | CAN_IT_ERROR_PASSIVE | CAN_IT_ERROR_WARNING | CAN_IT_ERROR) != HAL_OK) {
        HAL_CAN_Stop(&can); return HAL_ERROR;
    }
    active = *cfg; ready = 1;
    HAL_NVIC_ClearPendingIRQ(CAN1_RX0_IRQn); HAL_NVIC_ClearPendingIRQ(CAN1_SCE_IRQn);
    can_irq_enable();
    return HAL_OK;
}
HAL_StatusTypeDef bsp_can_send(const uint8_t *data, uint16_t len)
{
    CAN_TxHeaderTypeDef header = {0};
    uint32_t mailbox, tick, ok;
    uint8_t payload[8] = {0};
    ComEvent event = {.bus = COM_UART};
    if (!ready || len > 8 || (!data && len) || active.mode == CAN_MODE_SILENT) return HAL_ERROR;
    header.IDE = active.extended ? CAN_ID_EXT : CAN_ID_STD;
    header.RTR = active.remote ? CAN_RTR_REMOTE : CAN_RTR_DATA;
    header.StdId = active.id; header.ExtId = active.id; header.DLC = len;
    if (len && !active.remote) memcpy(payload, data, len);
    if (!HAL_CAN_GetTxMailboxesFreeLevel(&can)) return HAL_BUSY;
    if (HAL_CAN_AddTxMessage(&can, &header, payload, &mailbox) != HAL_OK) return HAL_ERROR;
    tick = HAL_GetTick();
    while (HAL_CAN_IsTxMessagePending(&can, mailbox)) {
        if ((HAL_GetTick() - tick) >= 100U || (can.Instance->ESR & CAN_ESR_BOFF)) {
            HAL_CAN_AbortTxRequest(&can, mailbox);
            /* Do not leave a timed-out frame retrying indefinitely on the bus. */
            tick = HAL_GetTick();
            while (HAL_CAN_IsTxMessagePending(&can, mailbox)) {
                if (HAL_GetTick() - tick >= 10U) {
                    ready = 0; HAL_CAN_Stop(&can); break;
                }
                vTaskDelay(1);
            }
            return HAL_TIMEOUT;
        }
        vTaskDelay(1);
    }
    ok = mailbox == CAN_TX_MAILBOX0 ? CAN_TSR_TXOK0 :
         mailbox == CAN_TX_MAILBOX1 ? CAN_TSR_TXOK1 : CAN_TSR_TXOK2;
    if (!(can.Instance->TSR & ok)) return HAL_ERROR;
    event.bus = COM_CAN; event.kind = COM_EVENT_TX; event.id = active.id;
    event.extended = active.extended; event.remote = active.remote; event.len = len;
    memcpy(event.data, payload, sizeof(payload)); com_event_post(&event);
    return HAL_OK;
}
void CAN1_RX0_IRQHandler(void) { HAL_CAN_IRQHandler(&can); }
void CAN1_SCE_IRQHandler(void) { HAL_CAN_IRQHandler(&can); }
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *handle)
{
    unsigned budget = 3; /* FIFO depth; bounded ISR under sustained traffic. */
    if (handle != &can) return;
    while (budget-- && HAL_CAN_GetRxFifoFillLevel(handle, CAN_RX_FIFO0)) {
        CAN_RxHeaderTypeDef header;
        ComEvent event = {.bus = COM_UART};
        if (HAL_CAN_GetRxMessage(handle, CAN_RX_FIFO0, &header, event.data) != HAL_OK) break;
        event.bus = COM_CAN; event.kind = COM_EVENT_RX;
        event.extended = header.IDE == CAN_ID_EXT; event.remote = header.RTR == CAN_RTR_REMOTE;
        event.id = event.extended ? header.ExtId : header.StdId;
        event.len = header.DLC > 8 ? 8 : header.DLC;
        com_event_post_isr(&event);
    }
}
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *handle)
{
    if (handle == &can) {
        com_error_post_isr(COM_CAN, HAL_CAN_GetError(handle));
        HAL_CAN_ResetError(handle);
    }
}
