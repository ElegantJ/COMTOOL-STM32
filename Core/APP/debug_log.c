#include "debug_log.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define LOG_CAPACITY 512U
#define LOG_LINE_SIZE 176U
static uint8_t ring[LOG_CAPACITY];
static volatile uint16_t head, tail;
static volatile uint32_t dropped;
static volatile uint8_t ready, panicking;

static void enqueue(const char *text, unsigned length)
{
    uint32_t mask = __get_PRIMASK();
    unsigned i, free_bytes;
    __disable_irq();
    if (!ready || panicking) { __set_PRIMASK(mask); return; }
    free_bytes = (tail - head - 1U) & (LOG_CAPACITY - 1U);
    if (length > free_bytes) ++dropped; /* Drop whole records, never wait for USB. */
    else {
        for (i = 0; i < length; ++i) {
            ring[head] = (uint8_t)text[i]; head = (head + 1U) & (LOG_CAPACITY - 1U);
        }
        if (length) USART1->CR1 |= USART_CR1_TXEIE;
    }
    __set_PRIMASK(mask);
}

void debug_log_init(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    USART1->CR1 &= ~USART_CR1_TXEIE;
    head = tail = 0; dropped = 0; panicking = 0;
    ready = (USART1->CR1 & (USART_CR1_UE | USART_CR1_TE)) == (USART_CR1_UE | USART_CR1_TE);
    __set_PRIMASK(mask);
}

void debug_log_printf(char level, const char *tag, const char *format, ...)
{
    char line[LOG_LINE_SIZE];
    int prefix, body; unsigned length; va_list args;
    /* Formatting is deliberately excluded from ISR context. */
    if (!ready || panicking || __get_IPSR() || !tag || !format) return;
    prefix = snprintf(line, sizeof(line), "[%010lu][%c][%.12s] ", (unsigned long)HAL_GetTick(), level, tag);
    if (prefix < 0 || (unsigned)prefix >= sizeof(line) - 3U) return;
    va_start(args, format);
    body = vsnprintf(line + prefix, sizeof(line) - (unsigned)prefix - 2U, format, args);
    va_end(args);
    /* Some embedded/Windows C libraries return -1 on truncation. */
    line[sizeof(line) - 3U] = 0;
    length = (unsigned)prefix + strlen(line + prefix);
    if (body < 0 || (unsigned)body >= sizeof(line) - (unsigned)prefix - 2U) {
        memcpy(line + length - 3U, "...", 3);
    }
    line[length++] = '\r'; line[length++] = '\n';
    enqueue(line, length);
}

void debug_log_putchar(int ch)
{
    char text[2]; unsigned length = 1;
    if (__get_IPSR()) return;
    if (ch == '\n') { text[0] = '\r'; text[1] = '\n'; length = 2; }
    else text[0] = (char)ch;
    enqueue(text, length);
}

void debug_log_irq(void)
{
    if ((USART1->CR1 & USART_CR1_TXEIE) && (USART1->SR & USART_SR_TXE)) {
        if (tail != head) {
            USART1->DR = ring[tail]; tail = (tail + 1U) & (LOG_CAPACITY - 1U);
        }
        if (tail == head) USART1->CR1 &= ~USART_CR1_TXEIE;
    }
}
uint32_t debug_log_dropped(void) { return dropped; }

static int panic_byte(char byte)
{
    unsigned budget = 200000U;
    while (!(USART1->SR & USART_SR_TXE)) if (!--budget) return 0;
    USART1->DR = (uint8_t)byte; return 1;
}
static int panic_text(const char *text)
{
    unsigned n = 0;
    if (!text) return 1;
    while (*text && n++ < 80) if (!panic_byte(*text++)) return 0;
    return 1;
}
static int panic_hex(uint32_t value)
{
    int shift; static const char hex[] = "0123456789ABCDEF";
    for (shift = 28; shift >= 0; shift -= 4) if (!panic_byte(hex[(value >> shift) & 15])) return 0;
    return 1;
}
void debug_log_panic(const char *reason)
{
    unsigned budget;
    __disable_irq();
    if (!ready || panicking) return;
    panicking = 1; USART1->CR1 &= ~USART_CR1_TXEIE;
    /* Pending normal records are intentionally abandoned after a fatal fault. */
    if (!panic_text("\r\n[FATAL] ") || !panic_text(reason) ||
        !panic_text(" CFSR=0x") || !panic_hex(SCB->CFSR) ||
        !panic_text(" HFSR=0x") || !panic_hex(SCB->HFSR) ||
        !panic_text(" MMFAR=0x") || !panic_hex(SCB->MMFAR) ||
        !panic_text(" BFAR=0x") || !panic_hex(SCB->BFAR) || !panic_text("\r\n")) return;
    budget = 200000U;
    while (!(USART1->SR & USART_SR_TC)) if (!--budget) break;
}

/* Keil MicroLIB printf retarget; prefer LOG_* for atomic, timestamped lines. */
int fputc(int ch, FILE *stream) { (void)stream; debug_log_putchar(ch); return ch; }
int fgetc(FILE *stream) { (void)stream; return EOF; }
