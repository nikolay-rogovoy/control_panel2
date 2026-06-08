#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

#include "stm32f1xx_hal.h"

#define LED_PIN GPIO_PIN_13
#define LED_PORT GPIOC
#define LED_TOGGLE_INTERVAL_MS 1000U

#define MCP_RST_PORT GPIOB
#define MCP_RST_PIN GPIO_PIN_5

#define MCP_ADDR_1 0x40U
#define MCP_ADDR_2 0x42U

#endif
