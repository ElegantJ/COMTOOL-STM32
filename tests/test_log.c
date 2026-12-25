#include "main.h"
#include "debug_log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL: %s line %d\n",#c,__LINE__);exit(1); } } while(0)
TestUSART log_usart;
TestSCB log_scb;
uint32_t irq_mask, exception_number;
uint32_t HAL_GetTick(void) { return 123; }
static unsigned drain(char *output)
{
    unsigned n=0;
    while (log_usart.CR1 & USART_CR1_TXEIE) {
        CHECK(n<512); debug_log_irq(); output[n++]=(char)log_usart.DR;
    }
    output[n]=0; return n;
}
static void init(void)
{
    log_usart.CR1=USART_CR1_UE|USART_CR1_TE;
    log_usart.SR=USART_SR_TXE|USART_SR_TC;
    irq_mask=0;exception_number=0;debug_log_init();
}
int main(void)
{
    unsigned n,i; char output[513],long_text[300];
    /* Calls before peripheral init are harmless. */
    debug_log_init();LOG_I("BOOT","before init");CHECK(!(log_usart.CR1&USART_CR1_TXEIE));
    init(); LOG_I("BOOT","value=%u",42U);
    CHECK(!irq_mask);drain(output);CHECK(!strcmp(output,"[0000000123][I][BOOT] value=42\r\n"));
    /* Whole-record admission, overflow count and wrap-around preserve data. */
    memset(long_text,'X',sizeof(long_text)-1);long_text[sizeof(long_text)-1]=0;
    for(i=0;i<20;++i) {
        LOG_W("LONG","%s",long_text);LOG_W("LONG","%s",long_text);LOG_W("LONG","%s",long_text);
        n=drain(output);CHECK(n==350);CHECK(!memcmp(output+170,"...\r\n",5));
        CHECK(!memcmp(output+345,"...\r\n",5));CHECK(debug_log_dropped()==i+1);
    }
    irq_mask=1;LOG_I("TEST","critical");CHECK(irq_mask==1);drain(output);irq_mask=0;
    exception_number=16;LOG_I("ISR","ignored");debug_log_putchar('X');CHECK(!(log_usart.CR1&USART_CR1_TXEIE));exception_number=0;
    debug_log_putchar('A');debug_log_putchar('\n');drain(output);CHECK(!strcmp(output,"A\r\n"));
    /* A non-ready TXE must not consume the queued byte. */
    debug_log_putchar('Z');log_usart.SR=0;debug_log_irq();CHECK(log_usart.CR1&USART_CR1_TXEIE);
    log_usart.SR=USART_SR_TXE|USART_SR_TC;drain(output);CHECK(!strcmp(output,"Z"));
    LOG_I("PENDING","will be discarded on panic");debug_log_panic("test fault");
    CHECK(irq_mask==1&&!(log_usart.CR1&USART_CR1_TXEIE)&&log_usart.DR=='\n');
    LOG_I("AFTER","ignored");CHECK(!(log_usart.CR1&USART_CR1_TXEIE));
    /* Peripheral stuck and frozen HAL tick cannot trap fatal logging forever. */
    init();log_usart.SR=0;debug_log_panic("stuck TXE");CHECK(irq_mask==1);
    init();log_usart.SR=USART_SR_TXE;debug_log_panic("stuck TC");CHECK(irq_mask==1);
    return 0;
}
