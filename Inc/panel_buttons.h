#ifndef __PANEL_BUTTONS_H
#define __PANEL_BUTTONS_H

#include "stm32f1xx_hal.h"

#define MCP_POLL_PERIOD_MS   10U
#define BUTTON_DEBOUNCE_MS   30U
#define TOTAL_BUTTONS        32U

typedef struct
{
    uint8_t raw_last;
    uint8_t stable;
    uint32_t changed_at_ms;
} ButtonDebounce_t;

void MCP_Processing(void *pvParameters);
HAL_StatusTypeDef Panel_GetPressedState(uint32_t *state);

#endif
