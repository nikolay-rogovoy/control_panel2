#include "i2c_bus.h"
#include "mcp23017.h"
#include "app_error.h"

I2C_HandleTypeDef hi2c1;
SemaphoreHandle_t xI2CMutex = NULL;
TaskHandle_t xRecoveryTaskHandle = NULL;

BaseType_t I2C_Lock(TickType_t timeout)
{
    if (xI2CMutex == NULL)
    {
        return pdFALSE;
    }

    return xSemaphoreTake(xI2CMutex, timeout);
}

void I2C_Unlock(void)
{
    if (xI2CMutex != NULL)
    {
        xSemaphoreGive(xI2CMutex);
    }
}

HAL_StatusTypeDef I2C_IsReady(uint8_t addr, uint32_t trials, uint32_t timeout)
{
    HAL_StatusTypeDef status;

    if (I2C_Lock(pdMS_TO_TICKS(I2C_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return HAL_BUSY;
    }

    status = HAL_I2C_IsDeviceReady(&hi2c1, addr, trials, timeout);
    I2C_Unlock();

    return status;
}

HAL_StatusTypeDef I2C_MemWrite(uint8_t addr, uint16_t reg, uint8_t *data, uint16_t size, uint32_t timeout)
{
    HAL_StatusTypeDef status;

    if (I2C_Lock(pdMS_TO_TICKS(I2C_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return HAL_BUSY;
    }

    status = HAL_I2C_Mem_Write(&hi2c1, addr, reg, I2C_MEMADD_SIZE_8BIT, data, size, timeout);
    I2C_Unlock();

    return status;
}

HAL_StatusTypeDef I2C_MemRead(uint8_t addr, uint16_t reg, uint8_t *data, uint16_t size, uint32_t timeout)
{
    HAL_StatusTypeDef status;

    if (I2C_Lock(pdMS_TO_TICKS(I2C_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return HAL_BUSY;
    }

    status = HAL_I2C_Mem_Read(&hi2c1, addr, reg, I2C_MEMADD_SIZE_8BIT, data, size, timeout);
    I2C_Unlock();

    return status;
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    if (hi2c->Instance == I2C1)
    {
        __HAL_RCC_I2C1_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();

        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    }
}

void MX_I2C1_Init(void)
{
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        Error_Handler();
    }

    I2C1->CR1 |= I2C_CR1_PE;
}

void vRecoveryTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (I2C_Lock(portMAX_DELAY) != pdTRUE)
        {
            continue;
        }

        HAL_I2C_DeInit(&hi2c1);

        GPIO_InitTypeDef gpio = {0};
        gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        gpio.Mode = GPIO_MODE_OUTPUT_OD;
        gpio.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(GPIOB, &gpio);

        for (int i = 0; i < 9; i++)
        {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
            vTaskDelay(1);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
            vTaskDelay(1);
        }

        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
        vTaskDelay(1);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
        vTaskDelay(1);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
        vTaskDelay(1);

        HAL_GPIO_WritePin(MCP_RST_PORT, MCP_RST_PIN, GPIO_PIN_RESET);
        vTaskDelay(10);
        HAL_GPIO_WritePin(MCP_RST_PORT, MCP_RST_PIN, GPIO_PIN_SET);
        vTaskDelay(50);

        MX_I2C1_Init();

        if (MCP_ReinitAll_NoLock() != HAL_OK)
        {
            Error_Handler();
        }

        I2C_Unlock();
    }
}
