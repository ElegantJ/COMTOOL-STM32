#ifndef COM_PARSE_H
#define COM_PARSE_H
#include <stdint.h>
int com_parse_hex(const char *text, uint8_t *data, uint16_t capacity, uint16_t *length);
int com_parse_uint(const char *text, unsigned base, uint32_t maximum, uint32_t *value);
#endif
