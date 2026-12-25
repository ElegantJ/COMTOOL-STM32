#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H
#include <stdint.h>

/* 0=off, 1=error, 2=warning, 3=info, 4=debug (includes bus traffic). */
#ifndef DEBUG_LOG_LEVEL
#define DEBUG_LOG_LEVEL 3
#endif
#define LOG_E(tag, ...) do { if(DEBUG_LOG_LEVEL >= 1) debug_log_printf('E',tag,__VA_ARGS__); } while(0)
#define LOG_W(tag, ...) do { if(DEBUG_LOG_LEVEL >= 2) debug_log_printf('W',tag,__VA_ARGS__); } while(0)
#define LOG_I(tag, ...) do { if(DEBUG_LOG_LEVEL >= 3) debug_log_printf('I',tag,__VA_ARGS__); } while(0)
#define LOG_D(tag, ...) do { if(DEBUG_LOG_LEVEL >= 4) debug_log_printf('D',tag,__VA_ARGS__); } while(0)

/* USART1 / CH340C only. Normal calls are task/boot context, never blocking. */
void debug_log_init(void);
void debug_log_printf(char level, const char *tag, const char *format, ...);
void debug_log_putchar(int ch);
void debug_log_irq(void);
uint32_t debug_log_dropped(void);
/* Fatal path: disables IRQs, bounded register polling, no HAL tick / RTOS / heap.
 * Must only be called on a path that will halt or reset afterwards. */
void debug_log_panic(const char *reason);
#endif
