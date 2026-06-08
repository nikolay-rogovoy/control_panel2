#include "panel_buttons.h"
#include "mcp23017.h"
#include "usbd_cdc_if.h"
#include "FreeRTOS.h"
#include "task.h"

static ButtonDebounce_t g_buttons[TOTAL_BUTTONS] = {0};

static void OnButtonPressed(uint8_t btn_index)
{
    char msg[24];
    int len = snprintf(msg, sizeof(msg), "E,%u,1\r\n", btn_index);
    if (len > 0)
    {
        CDC_Transmit_Async((uint8_t *)msg, (uint16_t)len);
    }
}

static void OnButtonReleased(uint8_t btn_index)
{
    char msg[24];
    int len = snprintf(msg, sizeof(msg), "E,%u,0\r\n", btn_index);
    if (len > 0)
    {
        CDC_Transmit_Async((uint8_t *)msg, (uint16_t)len);
    }
}

static void Buttons_InitFromCurrentState(uint16_t pressed1, uint16_t pressed2)
{
    uint32_t now = HAL_GetTick();

    for (uint8_t i = 0; i < 16; i++)
    {
        uint8_t state = (pressed1 >> i) & 0x01U;
        g_buttons[i].raw_last = state;
        g_buttons[i].stable = state;
        g_buttons[i].changed_at_ms = now;
    }

    for (uint8_t i = 0; i < 16; i++)
    {
        uint8_t state = (pressed2 >> i) & 0x01U;
        g_buttons[16 + i].raw_last = state;
        g_buttons[16 + i].stable = state;
        g_buttons[16 + i].changed_at_ms = now;
    }
}

static void Buttons_ProcessMask(uint16_t current_mask, uint8_t base_index)
{
    uint32_t now = HAL_GetTick();

    for (uint8_t bit = 0; bit < 16; bit++)
    {
        uint8_t idx = base_index + bit;
        uint8_t raw = (current_mask >> bit) & 0x01U;

        if (raw != g_buttons[idx].raw_last)
        {
            g_buttons[idx].raw_last = raw;
            g_buttons[idx].changed_at_ms = now;
        }

        if ((raw != g_buttons[idx].stable) &&
            ((now - g_buttons[idx].changed_at_ms) >= BUTTON_DEBOUNCE_MS))
        {
            g_buttons[idx].stable = raw;

            if (raw)
            {
                OnButtonPressed(idx);
            }
            else
            {
                OnButtonReleased(idx);
            }
        }
    }
}

HAL_StatusTypeDef Panel_GetPressedState(uint32_t *state)
{
    uint16_t pressed1 = 0, pressed2 = 0;
    HAL_StatusTypeDef st1, st2;

    if (state == NULL)
    {
        return HAL_ERROR;
    }

    st1 = MCP_ReadAllPressed(MCP_ADDR_1, &pressed1);
    st2 = MCP_ReadAllPressed(MCP_ADDR_2, &pressed2);

    if (st1 != HAL_OK || st2 != HAL_OK)
    {
        return HAL_ERROR;
    }

    *state = ((uint32_t)pressed2 << 16) | pressed1;
    return HAL_OK;
}

void MCP_Processing(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(MCP_POLL_PERIOD_MS);
    uint16_t pressed1 = 0, pressed2 = 0;
    HAL_StatusTypeDef st1, st2;
    uint8_t initialized = 0;

    (void)pvParameters;

    for (;;)
    {
        st1 = MCP_ReadAllPressed(MCP_ADDR_1, &pressed1);
        st2 = MCP_ReadAllPressed(MCP_ADDR_2, &pressed2);

        if ((st1 == HAL_OK) && (st2 == HAL_OK))
        {
            if (!initialized)
            {
                Buttons_InitFromCurrentState(pressed1, pressed2);
                initialized = 1;
            }
            else
            {
                Buttons_ProcessMask(pressed1, 0);
                Buttons_ProcessMask(pressed2, 16);
            }

            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13,
                (pressed1 || pressed2) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }

        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}