#ifndef MOCK_MAIN_H
#define MOCK_MAIN_H
#include <stdint.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {uint32_t ESR,TSR;} CAN_TypeDef;
extern CAN_TypeDef mock_can;
#define CAN1 (&mock_can)
#define HAL_CAN_STATE_LISTENING 2
#define CAN_MODE_NORMAL 0
#define CAN_MODE_LOOPBACK 1
#define CAN_MODE_SILENT 2
#define CAN_MODE_SILENT_LOOPBACK 3
#define CAN_SJW_1TQ 0
#define CAN_BS1_16TQ 15
#define CAN_BS2_4TQ 3
#define ENABLE 1
#define DISABLE 0
#define CAN_FILTERMODE_IDMASK 0
#define CAN_FILTERSCALE_32BIT 1
#define CAN_RX_FIFO0 0
#define CAN_IT_RX_FIFO0_MSG_PENDING 1
#define CAN_IT_RX_FIFO0_OVERRUN 2
#define CAN_IT_BUSOFF 4
#define CAN_IT_ERROR_PASSIVE 8
#define CAN_IT_ERROR_WARNING 16
#define CAN_IT_ERROR 32
#define CAN_ID_EXT 1
#define CAN_ID_STD 0
#define CAN_RTR_REMOTE 1
#define CAN_RTR_DATA 0
#define CAN_ESR_BOFF 4
#define CAN_TX_MAILBOX0 1
#define CAN_TX_MAILBOX1 2
#define CAN_TX_MAILBOX2 4
#define CAN_TSR_TXOK0 1
#define CAN_TSR_TXOK1 2
#define CAN_TSR_TXOK2 4
#define CAN1_RX0_IRQn 20
#define CAN1_SCE_IRQn 21
#define GPIO_PIN_11 0x800
#define GPIO_PIN_12 0x1000
#define GPIO_MODE_AF_PP 2
#define GPIO_NOPULL 0
#define GPIO_SPEED_FREQ_VERY_HIGH 3
#define GPIO_AF9_CAN1 9
#define GPIOA 1
#define __HAL_RCC_CAN1_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
typedef struct {uint32_t Pin,Mode,Pull,Speed,Alternate;} GPIO_InitTypeDef;
typedef struct {uint32_t Prescaler,Mode,SyncJumpWidth,TimeSeg1,TimeSeg2,TimeTriggeredMode,AutoBusOff,AutoWakeUp,AutoRetransmission,ReceiveFifoLocked,TransmitFifoPriority;} CAN_InitTypeDef;
typedef struct {CAN_TypeDef *Instance;CAN_InitTypeDef Init;uint32_t State,ErrorCode;} CAN_HandleTypeDef;
typedef struct {uint32_t FilterBank,FilterMode,FilterScale,FilterFIFOAssignment,FilterActivation,SlaveStartFilterBank,FilterIdHigh,FilterIdLow,FilterMaskIdHigh,FilterMaskIdLow;} CAN_FilterTypeDef;
typedef struct {uint32_t IDE,RTR,StdId,ExtId,DLC;} CAN_TxHeaderTypeDef;
typedef CAN_TxHeaderTypeDef CAN_RxHeaderTypeDef;
void HAL_NVIC_SetPriority(int,int,int);
void HAL_NVIC_EnableIRQ(int);
void HAL_NVIC_DisableIRQ(int);
void HAL_NVIC_ClearPendingIRQ(int);
void HAL_GPIO_Init(int,GPIO_InitTypeDef *);
uint32_t HAL_RCC_GetPCLK1Freq(void);
uint32_t HAL_GetTick(void);
HAL_StatusTypeDef HAL_CAN_Stop(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_DeInit(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_Init(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *,CAN_FilterTypeDef *);
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_ActivateNotification(CAN_HandleTypeDef *,uint32_t);
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(CAN_HandleTypeDef *);
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *,CAN_TxHeaderTypeDef *,uint8_t *,uint32_t *);
uint32_t HAL_CAN_IsTxMessagePending(CAN_HandleTypeDef *,uint32_t);
HAL_StatusTypeDef HAL_CAN_AbortTxRequest(CAN_HandleTypeDef *,uint32_t);
void HAL_CAN_IRQHandler(CAN_HandleTypeDef *);
uint32_t HAL_CAN_GetRxFifoFillLevel(CAN_HandleTypeDef *,uint32_t);
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *,uint32_t,CAN_RxHeaderTypeDef *,uint8_t *);
uint32_t HAL_CAN_GetError(CAN_HandleTypeDef *);
void HAL_CAN_ResetError(CAN_HandleTypeDef *);
#endif
