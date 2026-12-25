#ifndef LOG_MOCK_MAIN_H
#define LOG_MOCK_MAIN_H
#include <stdint.h>
typedef struct { volatile uint32_t SR, DR, CR1; } TestUSART;
typedef struct { volatile uint32_t CFSR, HFSR, MMFAR, BFAR; } TestSCB;
extern TestUSART log_usart;
extern TestSCB log_scb;
extern uint32_t irq_mask, exception_number;
#define USART1 (&log_usart)
#define SCB (&log_scb)
#define USART_CR1_UE (1U<<13)
#define USART_CR1_TE (1U<<3)
#define USART_CR1_TXEIE (1U<<7)
#define USART_SR_TXE (1U<<7)
#define USART_SR_TC (1U<<6)
static inline uint32_t __get_PRIMASK(void) { return irq_mask; }
static inline uint32_t __get_IPSR(void) { return exception_number; }
static inline void __disable_irq(void) { irq_mask=1; }
static inline void __set_PRIMASK(uint32_t value) { irq_mask=value; }
uint32_t HAL_GetTick(void);
#endif
