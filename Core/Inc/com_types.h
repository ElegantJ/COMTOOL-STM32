#ifndef COM_TYPES_H
#define COM_TYPES_H
#include <stdint.h>
#define COM_DATA_MAX 64U
typedef enum { COM_UART, COM_SPI, COM_I2C, COM_CAN, COM_BUS_COUNT } ComBus;
typedef struct { uint32_t baudrate, wordlength, stopbits, parity; } UART_Config_t;
typedef struct { uint32_t mode, dataSize, cpol, cpha, baudrate; } SPI_Config_t;
/* Legacy address: shifted left by one, e.g. 0x26 represents 7-bit 0x13. */
typedef struct { uint8_t address, mode, len; } I2C_Config_t;
typedef struct { uint32_t baudrate, mode, id; uint8_t extended, remote; } CAN_Config_t;
typedef union { UART_Config_t uart; SPI_Config_t spi; I2C_Config_t i2c; CAN_Config_t can; } ComConfig;
typedef enum { COM_EVENT_RX, COM_EVENT_TX, COM_EVENT_CONFIG, COM_EVENT_ERROR } ComEventKind;
typedef struct {
    ComBus bus;
    ComEventKind kind;
    uint32_t code, id;
    uint16_t len;
    uint8_t port, extended, remote;
    uint8_t data[COM_DATA_MAX];
} ComEvent;
#endif
