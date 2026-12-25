#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "bsp_i2c.h"
#include "com_events.h"
I2C_HandleTypeDef hi2c1;
static unsigned errors,rx_len,rx_calls,master_calls,armed,tx_len;static uint8_t captured[64];
void HAL_I2C_AddrCallback(I2C_HandleTypeDef *,uint8_t,uint16_t);
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *);
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *);
void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *);
void HAL_NVIC_DisableIRQ(int n){(void)n;}
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *h){h->State=0;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h){h->State=0;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_EnableListen_IT(I2C_HandleTypeDef *h){h->State=1;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_DisableListen_IT(I2C_HandleTypeDef *h){h->State=0;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *h,uint16_t a,uint8_t *d,uint16_t n,uint32_t t){(void)h;(void)t;assert(a==0x26&&n==1&&d[0]==0xAA);++master_calls;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *h,uint16_t a,uint8_t *d,uint16_t n,uint32_t t){(void)h;(void)t;assert(a==0x26&&n<=20);memset(d,0x55,n);++master_calls;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Slave_Seq_Receive_IT(I2C_HandleTypeDef *h,uint8_t *d,uint16_t n,uint32_t o){(void)o;assert(n==1);h->pBuffPtr=d;h->XferCount=n;++armed;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Slave_Seq_Transmit_IT(I2C_HandleTypeDef *h,uint8_t *d,uint16_t n,uint32_t o){(void)o;h->pBuffPtr=d;h->XferCount=n;return HAL_OK;}
uint32_t HAL_I2C_GetState(I2C_HandleTypeDef *h){return h->State;}
void com_data_post_isr(ComBus b,ComEventKind k,const uint8_t *d,uint16_t n){assert(b==COM_I2C&&n<=20);if(k==COM_EVENT_RX){rx_len=n;memcpy(captured,d,n);++rx_calls;}else tx_len=n;}
void com_data_post(ComBus b,ComEventKind k,const uint8_t *d,uint16_t n){com_data_post_isr(b,k,d,n);}
void com_error_post_isr(ComBus b,uint32_t e){assert(b==COM_I2C&&e);++errors;}
static void byte(uint8_t value){*hi2c1.pBuffPtr++=value;hi2c1.XferCount=0;HAL_I2C_SlaveRxCpltCallback(&hi2c1);}
int main(void){
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
 I2C_Config_t cfg={0x26,0,20};uint8_t cmd[]={0,0x26,0xAA};unsigned i,before;
 assert(bsp_i2c_configure(&cfg)==HAL_OK);
 assert(bsp_i2c_send(cmd,1)==HAL_ERROR&&bsp_i2c_send(cmd,2)==HAL_ERROR);
 assert(bsp_i2c_send(cmd,3)==HAL_OK&&master_calls==1);cmd[0]=1;
 assert(bsp_i2c_send(cmd,3)==HAL_ERROR);assert(bsp_i2c_send(cmd,2)==HAL_OK&&rx_len==20);
 cfg.len=21;assert(bsp_i2c_configure(&cfg)==HAL_ERROR);cfg.len=20;cfg.mode=1;
 assert(bsp_i2c_configure(&cfg)==HAL_OK);hi2c1.busy=1;
 assert(bsp_i2c_configure(&cfg)==HAL_BUSY);
 HAL_I2C_AddrCallback(&hi2c1,0,0x26);for(i=0;i<21;++i)byte(i);
 hi2c1.busy=0;hi2c1.ErrorCode=HAL_I2C_ERROR_AF;HAL_I2C_ErrorCallback(&hi2c1);HAL_I2C_ListenCpltCallback(&hi2c1);
 assert(rx_len==20&&errors==1);for(i=0;i<20;++i)assert(captured[i]==i);
 before=rx_calls;hi2c1.busy=1;HAL_I2C_AddrCallback(&hi2c1,1,0x26);hi2c1.XferCount=0;hi2c1.busy=0;HAL_I2C_ListenCpltCallback(&hi2c1);assert(rx_calls==before);
 hi2c1.busy=1;HAL_I2C_AddrCallback(&hi2c1,0,0x26);before=armed;hi2c1.busy=0;byte(0xBB);assert(armed==before);HAL_I2C_ListenCpltCallback(&hi2c1);assert(rx_len==1&&captured[0]==0xBB);
 bsp_i2c_poll(); /* Service poll completes recovery before processing a queued update. */
 { uint8_t reply[]={0x12,0x34};
   assert(bsp_i2c_set_response(reply,9)==HAL_ERROR);
   assert(bsp_i2c_set_response(reply,2)==HAL_OK);reply[0]=0xFF;
   hi2c1.busy=1;HAL_I2C_AddrCallback(&hi2c1,1,0x26);
   assert(hi2c1.XferCount==2&&hi2c1.pBuffPtr[0]==0x12);
   assert(bsp_i2c_set_response(reply,2)==HAL_BUSY&&hi2c1.pBuffPtr[0]==0x12);
   hi2c1.XferCount=1;hi2c1.busy=0;HAL_I2C_ListenCpltCallback(&hi2c1);assert(tx_len==1);
   assert(bsp_i2c_set_response(NULL,0)==HAL_OK);
   hi2c1.busy=1;HAL_I2C_AddrCallback(&hi2c1,1,0x26);
   assert(hi2c1.XferCount==8&&hi2c1.pBuffPtr[0]==0&&hi2c1.pBuffPtr[7]==0);
   hi2c1.busy=0;HAL_I2C_ListenCpltCallback(&hi2c1);
   cfg.mode=0;assert(bsp_i2c_configure(&cfg)==HAL_OK);assert(bsp_i2c_set_response(reply,2)==HAL_ERROR);
 }
 return 0;
}
