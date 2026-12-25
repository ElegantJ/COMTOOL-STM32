#ifndef BSP_I2C_H
#define BSP_I2C_H
#include "i2c.h"
#include "com_types.h"
#define I2C_REC_BUFF_SIZE 20U
HAL_StatusTypeDef bsp_i2c_configure(const I2C_Config_t *config);
HAL_StatusTypeDef bsp_i2c_send(uint8_t *data, uint16_t len);
void bsp_i2c_poll(void);
/* len=0 loads eight zero bytes. Update only between externally clocked transactions. */
HAL_StatusTypeDef bsp_i2c_set_response(const uint8_t *data, uint16_t len);
#endif
