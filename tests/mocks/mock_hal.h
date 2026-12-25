#ifndef MOCK_HAL
#define MOCK_HAL
#include "com_types.h"
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
HAL_StatusTypeDef bsp_uart_configure(const UART_Config_t *cfg);
HAL_StatusTypeDef bsp_spi_configure(const SPI_Config_t *cfg);
HAL_StatusTypeDef bsp_i2c_configure(const I2C_Config_t *cfg);
HAL_StatusTypeDef bsp_can_configure(const CAN_Config_t *cfg);
HAL_StatusTypeDef bsp_uart_send(uint8_t *data,uint16_t len);
HAL_StatusTypeDef bsp_spi_send(uint8_t *data,uint16_t len);
HAL_StatusTypeDef bsp_i2c_send(uint8_t *data,uint16_t len);
HAL_StatusTypeDef bsp_can_send(const uint8_t *data,uint16_t len);
HAL_StatusTypeDef bsp_uart_start(void);
HAL_StatusTypeDef bsp_uart_set_response(const uint8_t *,uint16_t);
HAL_StatusTypeDef bsp_spi_set_response(const uint8_t *,uint16_t);
HAL_StatusTypeDef bsp_i2c_set_response(const uint8_t *,uint16_t);
void bsp_uart_poll(void);
void bsp_spi_poll(void);
void bsp_i2c_poll(void);
#endif
