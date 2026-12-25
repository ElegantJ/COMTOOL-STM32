#include "com_parse.h"
static int digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
int com_parse_uint(const char *text, unsigned base, uint32_t maximum, uint32_t *value)
{
    uint32_t n = 0; int d;
    if (!text || !*text || !value || (base != 10 && base != 16)) return 0;
    while (*text) {
        d = digit(*text++);
        if (d < 0 || (unsigned)d >= base || (uint32_t)d > maximum || n > (maximum - d) / base) return 0;
        n = n * base + d;
    }
    *value = n; return 1;
}
int com_parse_hex(const char *text, uint8_t *data, uint16_t capacity, uint16_t *length)
{
    uint16_t count = 0;
    if (!text || !data || !length) return 0;
    *length = 0;
    while (*text) {
        unsigned value = 0, digits = 0;
        while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') ++text;
        if (!*text) break;
        while (*text && *text != ' ' && *text != '\t' && *text != '\r' && *text != '\n') {
            int d = digit(*text++);
            if (d < 0 || ++digits > 2) return 0;
            value = value * 16 + d;
        }
        if (count == capacity) return 0;
        data[count++] = (uint8_t)value;
    }
    *length = count; return 1;
}
