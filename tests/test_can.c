#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "bsp_can.h"
#include "com_events.h"
CAN_TypeDef mock_can;
static CAN_HandleTypeDef *handle;
static unsigned tick,clock_hz=42000000,tx_count,events,aborts,stall,rx_count;
static CAN_TxHeaderTypeDef sent;
static uint8_t payload[8];static ComEvent last;
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *);
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *);
void HAL_NVIC_SetPriority(int n,int p,int sub){(void)n;assert(p==5 && sub==0);}
void HAL_NVIC_EnableIRQ(int n){(void)n;}void HAL_NVIC_DisableIRQ(int n){(void)n;}void HAL_NVIC_ClearPendingIRQ(int n){(void)n;}
void HAL_GPIO_Init(int n,GPIO_InitTypeDef *g){assert(n==GPIOA&&g->Pin==(GPIO_PIN_11|GPIO_PIN_12));}
uint32_t HAL_RCC_GetPCLK1Freq(void){return clock_hz;}uint32_t HAL_GetTick(void){return tick;}
void vTaskDelay(unsigned n){tick+=n;}
HAL_StatusTypeDef HAL_CAN_Stop(CAN_HandleTypeDef *h){h->State=0;return HAL_OK;}
HAL_StatusTypeDef HAL_CAN_DeInit(CAN_HandleTypeDef *h){h->State=0;return HAL_OK;}
HAL_StatusTypeDef HAL_CAN_Init(CAN_HandleTypeDef *h){handle=h;return HAL_OK;}
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *h,CAN_FilterTypeDef *f){(void)h;assert(!f->FilterMaskIdHigh&&!f->FilterMaskIdLow);return HAL_OK;}
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *h){h->State=HAL_CAN_STATE_LISTENING;return HAL_OK;}
HAL_StatusTypeDef HAL_CAN_ActivateNotification(CAN_HandleTypeDef *h,uint32_t flags){(void)h;assert(flags&CAN_IT_RX_FIFO0_OVERRUN);return HAL_OK;}
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(CAN_HandleTypeDef *h){(void)h;return 3;}
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *h,CAN_TxHeaderTypeDef *head,uint8_t *data,uint32_t *mail){(void)h;sent=*head;memcpy(payload,data,8);*mail=CAN_TX_MAILBOX0;++tx_count;mock_can.TSR=CAN_TSR_TXOK0;return HAL_OK;}
uint32_t HAL_CAN_IsTxMessagePending(CAN_HandleTypeDef *h,uint32_t mail){(void)h;(void)mail;return stall;}
HAL_StatusTypeDef HAL_CAN_AbortTxRequest(CAN_HandleTypeDef *h,uint32_t mail){(void)h;(void)mail;stall=0;++aborts;return HAL_OK;}
void HAL_CAN_IRQHandler(CAN_HandleTypeDef *h){(void)h;}
uint32_t HAL_CAN_GetRxFifoFillLevel(CAN_HandleTypeDef *h,uint32_t fifo){(void)h;(void)fifo;return rx_count;}
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *h,uint32_t fifo,CAN_RxHeaderTypeDef *head,uint8_t *data){(void)h;(void)fifo;memset(head,0,sizeof(*head));head->IDE=CAN_ID_EXT;head->ExtId=0x12345;head->DLC=8;memset(data,0xAB,8);--rx_count;return HAL_OK;}
uint32_t HAL_CAN_GetError(CAN_HandleTypeDef *h){return h->ErrorCode;}
void HAL_CAN_ResetError(CAN_HandleTypeDef *h){h->ErrorCode=0;}
void com_event_post(const ComEvent *e){last=*e;++events;}void com_event_post_isr(const ComEvent *e){last=*e;++events;}
void com_error_post_isr(ComBus b,uint32_t code){assert(b==COM_CAN&&code==7);}
int main(void){
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
 CAN_Config_t cfg={500000,CAN_MODE_LOOPBACK,0x7FF,0,0};uint8_t data[9]={1,2,3,4,5,6,7,8,9};
 static const unsigned rates[]={50000,100000,125000,250000,500000,1000000};unsigned i;
 assert(bsp_can_send(data,1)==HAL_ERROR);
 for(i=0;i<6;++i){cfg.baudrate=rates[i];assert(bsp_can_configure(&cfg)==HAL_OK);assert(42000000/(21*handle->Init.Prescaler)==rates[i]);}
 cfg.id=0x800;assert(bsp_can_configure(&cfg)==HAL_ERROR);cfg.extended=1;cfg.id=0x1FFFFFFF;
 assert(bsp_can_configure(&cfg)==HAL_OK);assert(bsp_can_send(data,8)==HAL_OK);assert(sent.IDE==CAN_ID_EXT&&sent.ExtId==cfg.id&&payload[7]==8);
 assert(last.kind==COM_EVENT_TX&&last.extended&&last.id==cfg.id&&events==1);
 cfg.id=0x20000000;assert(bsp_can_configure(&cfg)==HAL_ERROR);cfg.id=0x123;
 cfg.remote=1;assert(bsp_can_configure(&cfg)==HAL_OK);assert(bsp_can_send(data,3)==HAL_OK);assert(sent.RTR==CAN_RTR_REMOTE&&sent.DLC==3&&payload[0]==0);
 assert(bsp_can_send(data,9)==HAL_ERROR&&tx_count==2);assert(bsp_can_send(data,0)==HAL_OK);
 stall=1;assert(bsp_can_send(data,1)==HAL_TIMEOUT);assert(aborts==1&&tick>=100&&events==3);
 cfg.mode=CAN_MODE_SILENT;assert(bsp_can_configure(&cfg)==HAL_OK);assert(bsp_can_send(data,1)==HAL_ERROR);
 clock_hz=41000000;assert(bsp_can_configure(&cfg)==HAL_ERROR);clock_hz=42000000;
 rx_count=5;HAL_CAN_RxFifo0MsgPendingCallback(handle);assert(rx_count==2&&last.extended&&last.id==0x12345&&last.data[7]==0xAB);
 handle->ErrorCode=7;HAL_CAN_ErrorCallback(handle);assert(handle->ErrorCode==0);return 0;
}
