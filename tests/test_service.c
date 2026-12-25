#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "com_service.h"
#include "com_parse.h"
#include "com_events.h"
#include "queue.h"
#include "task.h"
#include "mock_hal.h"
void debug_log_printf(char level,const char *tag,const char *format,...) { (void)level;(void)tag;(void)format; }
unsigned uxTaskGetStackHighWaterMark(TaskHandle_t task) { (void)task;return 768; }
struct TestQueue { unsigned capacity,size,head,tail,count; unsigned char data[8][128]; };
static void (*tasks[4])(void *); static void *arguments[4]; static unsigned task_count;
static jmp_buf stopped;
static int actions[32], action_count, event_count, fail_send;
static unsigned seen_baud;
QueueHandle_t xQueueCreate(unsigned count,unsigned size) {
    struct TestQueue *q=calloc(1,sizeof(*q)); assert(q && count<=8 && size<=128); q->capacity=count;q->size=size;return q;
}
int xQueueSend(QueueHandle_t q,const void *item,unsigned wait) {
    (void)wait; if(q->count==q->capacity)return 0;memcpy(q->data[q->tail],item,q->size);q->tail=(q->tail+1)%q->capacity;++q->count;return 1;
}
int xQueueReceive(QueueHandle_t q,void *item,unsigned wait) {
    (void)wait; if(!q->count)longjmp(stopped,1);memcpy(item,q->data[q->head],q->size);q->head=(q->head+1)%q->capacity;--q->count;return 1;
}
int xTaskCreate(void (*fn)(void *),const char *name,unsigned stack,void *arg,unsigned priority,TaskHandle_t *h) {
    (void)name;(void)h;assert(stack>=512 && priority==2);tasks[task_count]=fn;arguments[task_count++]=arg;return 1;
}
void vTaskDelay(unsigned ticks) {(void)ticks;}
void com_event_post(const ComEvent *e) { assert(e->kind==COM_EVENT_CONFIG || e->kind==COM_EVENT_ERROR);++event_count; }
HAL_StatusTypeDef bsp_uart_start(void){return HAL_OK;}
void bsp_uart_poll(void){} void bsp_spi_poll(void){} void bsp_i2c_poll(void){}
HAL_StatusTypeDef bsp_uart_configure(const UART_Config_t *c){seen_baud=c->baudrate;actions[action_count++]=10;return HAL_OK;}
HAL_StatusTypeDef bsp_spi_configure(const SPI_Config_t *c){(void)c;return HAL_OK;}
HAL_StatusTypeDef bsp_i2c_configure(const I2C_Config_t *c){(void)c;return HAL_OK;}
HAL_StatusTypeDef bsp_can_configure(const CAN_Config_t *c){assert(c->id==0x123);actions[action_count++]=13;return HAL_OK;}
HAL_StatusTypeDef bsp_uart_send(uint8_t *d,uint16_t n){assert(n==1 && *d==0xAB);assert(seen_baud==9600);actions[action_count++]=20;return fail_send?HAL_TIMEOUT:HAL_OK;}
HAL_StatusTypeDef bsp_spi_send(uint8_t *d,uint16_t n){(void)d;(void)n;return HAL_OK;}
HAL_StatusTypeDef bsp_i2c_send(uint8_t *d,uint16_t n){(void)d;(void)n;return HAL_OK;}
HAL_StatusTypeDef bsp_can_send(const uint8_t *d,uint16_t n){assert(n==1 && *d==0xAB);actions[action_count++]=23;return HAL_OK;}
HAL_StatusTypeDef bsp_uart_set_response(const uint8_t *d,uint16_t n){assert(n==1 && d[0]==0xCC);return HAL_OK;}
HAL_StatusTypeDef bsp_spi_set_response(const uint8_t *d,uint16_t n){(void)d; assert(n<=32);return HAL_BUSY;}
HAL_StatusTypeDef bsp_i2c_set_response(const uint8_t *d,uint16_t n){(void)d; assert(n<=8);return HAL_OK;}
static void drain(unsigned bus){if(!setjmp(stopped))tasks[bus](arguments[bus]);}
int main(void) {
#ifdef _WIN32
 _set_error_mode(_OUT_TO_STDERR);
#endif
    uint8_t bytes[65]={0}; uint16_t len=99; uint32_t value=0; char input[196]; unsigned i;
    assert(com_parse_hex("01 aB F\t00\r\nFF",bytes,64,&len)&&len==5&&bytes[1]==0xAB&&bytes[2]==15);
    assert(!com_parse_hex("01 GG 02",bytes,64,&len)&&len==0);
    assert(!com_parse_hex("100",bytes,64,&len)); assert(!com_parse_hex("-1",bytes,64,&len));
    assert(!com_parse_hex("0xFF",bytes,64,&len));
    for(i=0;i<65;++i)memcpy(input+i*3,"AA ",3);input[195]=0;
    assert(!com_parse_hex(input,bytes,64,&len));input[192]=0;
    assert(com_parse_hex(input,bytes,64,&len)&&len==64);
    assert(com_parse_hex("  ",bytes,64,&len)&&len==0);
    assert(com_parse_uint("1FFFFFFF",16,0x1FFFFFFF,&value)&&value==0x1FFFFFFF);
    assert(!com_parse_uint("20000000",16,0x1FFFFFFF,&value));
    assert(!com_parse_uint("FFFFFFFFFFFFFFFFFFFF",16,0xFFFFFFFF,&value));
    assert(!com_parse_uint("",16,255,&value)); assert(!com_parse_uint("+1",16,255,&value));
    assert(com_parse_uint("14",16,20,&value)&&value==20);
    assert(!com_parse_uint("15",16,20,&value));
    assert(!com_send(COM_UART,bytes,1)); assert(com_service_init()); assert(task_count==4);
    { ComConfig cfg={0}; cfg.uart.baudrate=9600;assert(com_configure(COM_UART,&cfg));cfg.uart.baudrate=115200;
      bytes[0]=0xAB;assert(com_send(COM_UART,bytes,1));
      cfg.can.id=0x123;assert(com_configure(COM_CAN,&cfg));assert(com_send(COM_CAN,bytes,1));bytes[0]=0;
      drain(COM_CAN);drain(COM_UART);
      assert(action_count==4&&actions[0]==13&&actions[1]==23&&actions[2]==10&&actions[3]==20);assert(event_count==2);
    }
    assert(!com_send(COM_BUS_COUNT,bytes,1));assert(!com_send(COM_UART,bytes,65));
    assert(!com_configure(COM_UART,NULL));
    bytes[0]=0xAB;for(i=0;i<8;++i)assert(com_send(COM_UART,bytes,1));assert(!com_send(COM_UART,bytes,1));
    fail_send=1;drain(COM_UART);assert(event_count==10);
    { ComResult result; uint32_t ticket; uint8_t response=0xCC;
      ticket=com_request_response(COM_UART,&response,1); assert(ticket); response=0;
      assert(!com_result(COM_UART,ticket,&result)); drain(COM_UART);
      assert(com_result(COM_UART,ticket,&result)&&result.status==HAL_OK&&result.operation==COM_OP_RESPONSE);
      assert(!com_result(COM_UART,ticket+1,&result));
      assert(!com_request_response(COM_CAN,bytes,1)); assert(!com_request_response(COM_SPI,bytes,33));
      assert(!com_request_response(COM_I2C,bytes,9));
      ticket=com_request_response(COM_SPI,bytes,1); drain(COM_SPI);
      assert(com_result(COM_SPI,ticket,&result)&&result.status==HAL_BUSY);
    }
    return 0;
}
