#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "bsp_spi.h"
#include "com_events.h"
static SPI_TypeDef instance;static DMA_HandleTypeDef dma;
SPI_HandleTypeDef hspi1={.Instance=&instance,.hdmarx=&dma};
static int cs=1,fail,tx_events,rx_events;static uint16_t last_len;static uint8_t *rx,*slave_tx;
void HAL_GPIO_EXTI_Callback(uint16_t);
void HAL_SPI_AbortCpltCallback(SPI_HandleTypeDef *);
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *);
void HAL_GPIO_EXTI_IRQHandler(int p){HAL_GPIO_EXTI_Callback(p);}
int HAL_GPIO_ReadPin(int g,int p){(void)g;(void)p;return cs;}
void HAL_GPIO_WritePin(int g,int p,int v){(void)g;(void)p;cs=v;}
void HAL_GPIO_Init(int g,GPIO_InitTypeDef *p){(void)g;(void)p;}
void HAL_NVIC_DisableIRQ(int n){(void)n;}void HAL_NVIC_EnableIRQ(int n){(void)n;}void HAL_NVIC_ClearPendingIRQ(int n){(void)n;}
void HAL_NVIC_SetPriority(int n,int p,int s){(void)n;assert(p==5&&s==0);}
void vTaskDelay(unsigned n){assert(n>=1);}
HAL_StatusTypeDef HAL_SPI_Abort(SPI_HandleTypeDef *h){(void)h;return HAL_OK;}
HAL_StatusTypeDef HAL_SPI_DeInit(SPI_HandleTypeDef *h){(void)h;return HAL_OK;}
HAL_StatusTypeDef HAL_SPI_Init(SPI_HandleTypeDef *h){(void)h;return HAL_OK;}
HAL_StatusTypeDef HAL_SPI_Abort_IT(SPI_HandleTypeDef *h){h->hdmarx->counter=0;HAL_SPI_AbortCpltCallback(h);return HAL_OK;}
HAL_StatusTypeDef HAL_SPI_TransmitReceive_DMA(SPI_HandleTypeDef *h,uint8_t *tx,uint8_t *data,uint16_t n){slave_tx=tx;rx=data;memset(data,0xAA,n);h->hdmarx->counter=n;return HAL_OK;}
HAL_StatusTypeDef HAL_SPI_TransmitReceive(SPI_HandleTypeDef *h,uint8_t *tx,uint8_t *data,uint16_t n,uint32_t timeout){(void)h;(void)tx;(void)timeout;assert(!cs&&n<=32);memset(data,0xBB,n);return fail?HAL_TIMEOUT:HAL_OK;}
void com_data_post_isr(ComBus b,ComEventKind k,const uint8_t *d,uint16_t n){assert(b==COM_SPI&&n<=32&&d);last_len=n;if(k==COM_EVENT_TX)++tx_events;else ++rx_events;}
void com_data_post(ComBus b,ComEventKind k,const uint8_t *d,uint16_t n){com_data_post_isr(b,k,d,n);}
void com_error_post_isr(ComBus b,uint32_t e){assert(b==COM_SPI&&e);}
int main(void){
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
 SPI_Config_t cfg={SPI_MODE_MASTER,8,0,0,256};uint8_t data[33]={0};
 assert(bsp_spi_configure(&cfg)==HAL_OK&&cs);
 assert(bsp_spi_send(data,33)==HAL_ERROR&&cs);assert(bsp_spi_send(data,0)==HAL_ERROR);
 assert(bsp_spi_send(data,32)==HAL_OK&&cs&&last_len==32&&tx_events==1&&rx_events==1);
 fail=1;assert(bsp_spi_send(data,1)==HAL_TIMEOUT&&cs&&tx_events==1&&rx_events==1);
 cfg.mode=SPI_MODE_SLAVE;assert(bsp_spi_configure(&cfg)==HAL_OK);
 cs=0;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);assert(rx&&bsp_spi_configure(&cfg)==HAL_BUSY);
 dma.counter=27;cs=1;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);assert(last_len==5&&tx_events==2&&rx_events==2);
 cs=0;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);dma.counter=0;HAL_SPI_TxRxCpltCallback(&hspi1);cs=1;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
 assert(last_len==32&&tx_events==3&&rx_events==3);
 cs=0;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);dma.counter=30;hspi1.ErrorCode=32;cs=1;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
 assert(tx_events==3&&rx_events==3);bsp_spi_poll();
 { uint8_t reply[]={0x12,0x34}; hspi1.ErrorCode=0;
   assert(bsp_spi_set_response(data,33)==HAL_ERROR);
   assert(bsp_spi_set_response(reply,2)==HAL_OK);reply[0]=0xFF;
   cs=0;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);assert(slave_tx[0]==0x12&&slave_tx[1]==0x34&&slave_tx[2]==0&&slave_tx[31]==0);
   assert(bsp_spi_set_response(reply,2)==HAL_BUSY&&slave_tx[0]==0x12);
   dma.counter=30;cs=1;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
   assert(bsp_spi_set_response(NULL,0)==HAL_OK);
   cs=0;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);assert(slave_tx[0]==0&&slave_tx[1]==0);
   cs=1;HAL_GPIO_EXTI_Callback(GPIO_PIN_4);
   cfg.mode=SPI_MODE_MASTER;assert(bsp_spi_configure(&cfg)==HAL_OK);
   assert(bsp_spi_set_response(reply,2)==HAL_ERROR);
 }
 return 0;
}
