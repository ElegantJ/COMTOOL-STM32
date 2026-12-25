#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#undef assert
#define assert(c) do { if(!(c)){fprintf(stderr,"FAIL: %s line %d\n",#c,__LINE__);exit(1);} } while(0)
#include <string.h>
#include "usart.h"
#include "com_events.h"
#include "BSP_USART.h"
static DMA_HandleTypeDef dma[2];
UART_HandleTypeDef huart1={.hdmarx=&dma[1]},huart2={.hdmarx=&dma[0]};
static uint8_t *buffers[2];static unsigned received,events,starts;static uint8_t output[1024];
static unsigned transmits;static uint8_t last_tx[64];static uint16_t last_tx_len;
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *,uint16_t);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *);
HAL_StatusTypeDef HAL_UARTEx_ReceiveToIdle_DMA(UART_HandleTypeDef *h,uint8_t *b,uint16_t n){assert(n==128);assert(h==&huart2);buffers[0]=b;h->hdmarx->counter=n;++starts;return HAL_OK;}
HAL_StatusTypeDef HAL_UART_Abort(UART_HandleTypeDef *h){assert(h==&huart2);return HAL_OK;}
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *h){assert(h==&huart2);return HAL_OK;}
HAL_StatusTypeDef HAL_UART_DeInit(UART_HandleTypeDef *h){assert(h==&huart2);return HAL_OK;}
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *h){assert(h==&huart2);return HAL_OK;}
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *h,uint8_t *b,uint16_t n,uint32_t timeout){assert(h==&huart2);(void)timeout;memcpy(last_tx,b,n);last_tx_len=n;++transmits;return HAL_OK;}
void com_event_post_isr(const ComEvent *e){assert(e->port==2);assert(e->len<=64);memcpy(output+received,e->data,e->len);received+=e->len;++events;}
void com_event_post(const ComEvent *e){if(e->kind==COM_EVENT_TX)assert(e->port==2);}
void com_error_post_isr(ComBus b,uint32_t e){assert(b==COM_UART);(void)e;}
int main(void){
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
 unsigned i; UART_Config_t cfg={115200,UART_WORDLENGTH_9B,UART_STOPBITS_1,UART_PARITY_NONE};
 assert(bsp_uart_start()==HAL_OK&&starts==1);
 for(i=0;i<128;++i)buffers[0][i]=i;
 dma[0].counter=64;HAL_UARTEx_RxEventCallback(&huart2,64);assert(received==64);
 HAL_UARTEx_RxEventCallback(&huart2,64);assert(received==64);
 dma[0].counter=0;HAL_UARTEx_RxEventCallback(&huart2,128);assert(received==128);
 for(i=0;i<128;++i)assert(output[i]==i);
 for(i=0;i<80;++i)buffers[0][i]=128+i;
 dma[0].counter=48;HAL_UARTEx_RxEventCallback(&huart2,80);assert(received==208);
 /* Pending HT delivered after IDLE: must not replay a whole stale ring. */
 HAL_UARTEx_RxEventCallback(&huart2,64);assert(received==208);
 for(i=0;i<208;++i)assert(output[i]==(uint8_t)i);
 assert(bsp_uart_configure(&cfg)==HAL_ERROR);assert(starts==1);
 cfg.parity=UART_PARITY_EVEN;assert(bsp_uart_configure(&cfg)==HAL_OK);assert(starts==2);
 dma[1].counter=127;HAL_UARTEx_RxEventCallback(&huart1,1);assert(received==208);
 huart2.ErrorCode=8;HAL_UART_ErrorCallback(&huart2);bsp_uart_poll();assert(starts==3);
 assert(bsp_uart_send(output,65)==HAL_ERROR);assert(bsp_uart_send(output,0)==HAL_ERROR);
 assert(events==4);
 { uint8_t reply[]={0x4F,0x4B};unsigned previous;
   assert(bsp_uart_set_response(reply,65)==HAL_ERROR);
   assert(bsp_uart_set_response(reply,2)==HAL_OK);reply[0]=0;
   buffers[0][0]='A';dma[0].counter=127;HAL_UARTEx_RxEventCallback(&huart2,1);bsp_uart_poll();assert(!transmits);
   buffers[0][1]='B';buffers[0][2]='\n';dma[0].counter=125;HAL_UARTEx_RxEventCallback(&huart2,3);
   assert(!transmits);bsp_uart_poll();assert(transmits==1&&last_tx_len==2&&last_tx[0]==0x4F);
   memcpy(buffers[0]+3,"C\nD\n",4);dma[0].counter=121;HAL_UARTEx_RxEventCallback(&huart2,7);bsp_uart_poll();bsp_uart_poll();assert(transmits==3);
   assert(bsp_uart_configure(&cfg)==HAL_OK);assert(bsp_uart_set_response(reply,2)==HAL_OK);
   memset(buffers[0],'X',65);dma[0].counter=63;HAL_UARTEx_RxEventCallback(&huart2,65);bsp_uart_poll();assert(transmits==3);
   buffers[0][65]='\n';dma[0].counter=62;HAL_UARTEx_RxEventCallback(&huart2,66);bsp_uart_poll();assert(transmits==3);
   buffers[0][66]='Y';buffers[0][67]='\n';dma[0].counter=60;HAL_UARTEx_RxEventCallback(&huart2,68);bsp_uart_poll();assert(transmits==4);
   previous=transmits;dma[1].counter=126;HAL_UARTEx_RxEventCallback(&huart1,2);bsp_uart_poll();assert(transmits==previous);
   memcpy(buffers[0]+68,"Z\n",2);dma[0].counter=58;HAL_UARTEx_RxEventCallback(&huart2,70);
   assert(bsp_uart_set_response(NULL,0)==HAL_OK);bsp_uart_poll();assert(transmits==previous);
 }
 return 0;
}
