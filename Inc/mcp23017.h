#pragma once
#include "board_config.h"
#include "stm32f1xx_hal.h"

HAL_StatusTypeDef MCP_Init_Inputs(uint8_t addr);
HAL_StatusTypeDef MCP_ReadAll(uint8_t addr, uint16_t *value);
HAL_StatusTypeDef MCP_ReadAllPressed(uint8_t addr, uint16_t *value);
uint8_t MCP_Check(uint8_t addr);
void MCP_Init_RST_Pin(void);
HAL_StatusTypeDef MCP_ReinitAll_NoLock(void);

