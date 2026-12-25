#ifndef BSP_SPI_H
#define BSP_SPI_H
#include "spi.h"
#include "com_types.h"
#define SPI_BUFFER_SIZE 32U
#define SPI_NSS_GPIO_PORT GPIOA
#define SPI_NSS_GPIO_PIN GPIO_PIN_4
HAL_StatusTypeDef bsp_spi_configure(const SPI_Config_t *config);
HAL_StatusTypeDef bsp_spi_send(uint8_t *data, uint16_t len);
void bsp_spi_poll(void);
/* len=0 clears the response to zeros; SPI still clocks 32 bytes, padded with 0. */
HAL_StatusTypeDef bsp_spi_set_response(const uint8_t *data, uint16_t len);
#endif
