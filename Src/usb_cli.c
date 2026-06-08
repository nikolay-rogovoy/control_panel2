#include "usb_cli.h"
#include "panel_buttons.h"
#include "usbd_cdc_if.h"

StreamBufferHandle_t xUsbRxStream = NULL;
TaskHandle_t xLEDTaskHandle = NULL;

void USB_SendPanelState(void)
{
    uint32_t state = 0;
    char msg[32];

    if (Panel_GetPressedState(&state) == HAL_OK)
    {
        int len = snprintf(msg, sizeof(msg), "\r\nSTATE,%08lX\r\n", state);
        if (len > 0)
        {
            CDC_Transmit_Async((uint8_t *)msg, (uint16_t)len);
        }
    }
    else
    {
        CDC_Transmit_Async((uint8_t *)"\r\nERR,STATE_READ\r\n", 18);
    }
}

void USBTask(void *pvParameters)
{
    char line_buffer[256] = {0};
    uint16_t pos = 0;
    uint8_t rx_chunk[32];

    (void)pvParameters;
    memset(line_buffer, 0, sizeof(line_buffer));

    for (;;)
    {
        size_t received = xStreamBufferReceive(xUsbRxStream, rx_chunk, sizeof(rx_chunk), portMAX_DELAY);

        for (size_t i = 0; i < received; i++)
        {
            uint8_t c = rx_chunk[i];

            if (c == '\r' || c == '\n')
            {
                if (pos > 0)
                {
                    line_buffer[pos] = '\0';

                    if (strcmp(line_buffer, "LED_ON") == 0)
                    {
                        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);
                        vTaskResume(xLEDTaskHandle);
                        CDC_Transmit_Async((uint8_t *)"\r\nLED ON\r\n", 11);
                    }
                    else if (strcmp(line_buffer, "LED_OFF") == 0)
                    {
                        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
                        vTaskSuspend(xLEDTaskHandle);
                        CDC_Transmit_Async((uint8_t *)"\r\nLED OFF\r\n", 12);
                    }
                    else if (strcmp(line_buffer, "STATUS") == 0)
                    {
                        char status[64];
                        sprintf(status, "\r\nUptime: %lu ms\r\n", HAL_GetTick());
                        CDC_Transmit_Async((uint8_t *)status, strlen(status));
                    }
                    else if (strcmp(line_buffer, "GET_STATE") == 0)
                    {
                        USB_SendPanelState();
                    }
                    else if (strcmp(line_buffer, "HELP") == 0)
                    {
                        CDC_Transmit_Async((uint8_t *)"\r\n", 2);
                        CDC_Transmit_Async((uint8_t *)"Commands: LED_ON, LED_OFF, STATUS, HELP, GET_STATE\r\n", 52);
                    }
                    else
                    {
                        CDC_Transmit_Async((uint8_t *)"\r\n", 2);
                        CDC_Transmit_Async((uint8_t *)"Uncnown command\r\n", 20);
                        CDC_Transmit_Async((uint8_t *)line_buffer, pos);
                        CDC_Transmit_Async((uint8_t *)"\r\n", 2);
                    }

                    pos = 0;
                    memset(line_buffer, 0, sizeof(line_buffer));
                }
            }
            else if (c == '\b' || c == 0x7F)
            {
                if (pos > 0)
                {
                    pos--;
                    line_buffer[pos] = '\0';
                    CDC_Transmit_Async((uint8_t *)"\b \b", 3);
                }
            }
            else if (c >= 0x20 && c <= 0x7E)
            {
                if (pos < sizeof(line_buffer) - 1)
                {
                    line_buffer[pos++] = c;
                    CDC_Transmit_Async(&c, 1);
                }
                else
                {
                    CDC_Transmit_Async((uint8_t *)"\r\nBuffer overflow!\r\n", 22);
                    pos = 0;
                    memset(line_buffer, 0, sizeof(line_buffer));
                }
            }
        }
    }
}