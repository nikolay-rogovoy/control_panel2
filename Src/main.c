#include "main.h"
#include "usb_device.h"
#include "FreeRTOS.h"
#include "task.h"

#include "usbd_cdc_if.h"
#include "i2c_bus.h"
#include "mcp23017.h"
#include "panel_buttons.h"
#include "usb_cli.h"

static void MX_GPIO_Init(void);

void vLEDTask(void *pvParameters)
{
    (void)pvParameters; // Подавляем warning о неиспользуемом параметре

    /* Бесконечный цикл задачи */
    for (;;)
    {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);

        /* Задержка в миллисекундах (FreeRTOS) */
        vTaskDelay(pdMS_TO_TICKS(LED_TOGGLE_INTERVAL_MS));
    }
}

int main(void)
{
    HAL_Init();
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
    SystemClock_Config();
    MX_GPIO_Init();
    MCP_Init_RST_Pin();

    MX_USB_DEVICE_Init();

    MX_I2C1_Init();

    xI2CMutex = xSemaphoreCreateMutex();
    if (xI2CMutex == NULL)
    {
        Error_Handler();
    }

    xUsbRxStream = xStreamBufferCreate(USB_RX_STREAM_SIZE, USB_RX_TRIGGER_LEVEL);
    if (xUsbRxStream == NULL)
    {
        Error_Handler();
    }

    xTaskCreate(vRecoveryTask, "FullRecovery", 256, NULL, 1, &xRecoveryTaskHandle);
    if (MCP_Check(MCP_ADDR_1) && MCP_Check(MCP_ADDR_2))
    {
        if (MCP_Init_Inputs(MCP_ADDR_1) != HAL_OK)
        {
            Error_Handler();
        }

        if (MCP_Init_Inputs(MCP_ADDR_2) != HAL_OK)
        {
            Error_Handler();
        }

        xTaskCreate(MCP_Processing, "MCP_Processing", 256, NULL, 3, NULL);
    }
    else
    {
        // MCP НЕ найден — быстрое мигание (ошибка)
        while (1)
        {
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
            HAL_Delay(200);
        }
    }

    // Пока отключим, запускам минимальную версию
    xTaskCreate(USBTask, "USB Task", 256, NULL, 2, NULL);
    xTaskCreate(CDC_SendTask, "USBSend", 256, NULL, 2, NULL);
    // xTaskCreate(vLEDTask, "LED", 128, NULL, 1, &xLEDTaskHandle);

    vTaskStartScheduler();
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitStruct.Pin = LED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
    PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        Error_Handler();
    }
}

void _init(void)
{
    /* Пустая функция для C++ инициализации */
}
