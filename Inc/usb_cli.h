#ifndef __USB_CLI_H
#define __USB_CLI_H

#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"
#include "board_config.h"

#define USB_RX_STREAM_SIZE    256U
#define USB_RX_TRIGGER_LEVEL  1U

extern StreamBufferHandle_t xUsbRxStream;
extern TaskHandle_t xLEDTaskHandle;

void USBTask(void *pvParameters);
void USB_SendPanelState(void);

#endif
