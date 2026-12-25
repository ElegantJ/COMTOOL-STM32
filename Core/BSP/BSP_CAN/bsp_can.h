#ifndef BSP_CAN_H
#define BSP_CAN_H
#include "main.h"
#include "com_types.h"
HAL_StatusTypeDef bsp_can_configure(const CAN_Config_t *config);
HAL_StatusTypeDef bsp_can_send(const uint8_t *data, uint16_t len);
#endif
