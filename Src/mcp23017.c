#include "mcp23017.h"
#include "i2c_bus.h"

#define MCP_GPIOA 0x12U
#define MCP_GPIOB 0x13U
#define MCP_IODIRA 0x00U
#define MCP_IODIRB 0x01U
#define MCP_GPPUA 0x0CU
#define MCP_GPPUB 0x0DU

uint8_t MCP_Check(uint8_t addr)
{
    return (I2C_IsReady(addr, 3, 100) == HAL_OK);
}

static HAL_StatusTypeDef MCP_Init_Inputs_NoLock(uint8_t addr)
{
    uint8_t data = 0xFF;
    HAL_StatusTypeDef status;

    status = HAL_I2C_Mem_Write(&hi2c1, addr, MCP_IODIRA, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    if (status != HAL_OK)
        return status;

    status = HAL_I2C_Mem_Write(&hi2c1, addr, MCP_IODIRB, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    if (status != HAL_OK)
        return status;

    status = HAL_I2C_Mem_Write(&hi2c1, addr, MCP_GPPUA, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    if (status != HAL_OK)
        return status;

    status = HAL_I2C_Mem_Write(&hi2c1, addr, MCP_GPPUB, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    if (status != HAL_OK)
        return status;

    return HAL_OK;
}

HAL_StatusTypeDef MCP_ReinitAll_NoLock(void)
{
    HAL_StatusTypeDef status;

    status = MCP_Init_Inputs_NoLock(MCP_ADDR_1);
    if (status != HAL_OK)
    {
        return status;
    }

    status = MCP_Init_Inputs_NoLock(MCP_ADDR_2);
    if (status != HAL_OK)
    {
        return status;
    }

    return HAL_OK;
}

HAL_StatusTypeDef MCP_Init_Inputs(uint8_t addr)
{
    HAL_StatusTypeDef status;

    if (I2C_Lock(pdMS_TO_TICKS(I2C_LOCK_TIMEOUT_MS)) != pdTRUE)
    {
        return HAL_BUSY;
    }

    status = MCP_Init_Inputs_NoLock(addr);
    I2C_Unlock();

    return status;
}

HAL_StatusTypeDef MCP_ReadAll(uint8_t addr, uint16_t *value)
{
    uint8_t porta = 0, portb = 0;
    HAL_StatusTypeDef status;

    if (value == NULL)
    {
        return HAL_ERROR;
    }

    status = I2C_MemRead(addr, MCP_GPIOA, &porta, 1, 100);
    if (status != HAL_OK)
    {
        if (xRecoveryTaskHandle)
        {
            xTaskNotifyGive(xRecoveryTaskHandle);
        }
        return status;
    }

    status = I2C_MemRead(addr, MCP_GPIOB, &portb, 1, 100);
    if (status != HAL_OK)
    {
        if (xRecoveryTaskHandle)
        {
            xTaskNotifyGive(xRecoveryTaskHandle);
        }
        return status;
    }

    if (portb == 0x1F && porta == 0x1F)
    {
        if (xRecoveryTaskHandle)
        {
            xTaskNotifyGive(xRecoveryTaskHandle);
        }
        return HAL_ERROR;
    }

    *value = ((uint16_t)portb << 8) | porta;
    return HAL_OK;
}

HAL_StatusTypeDef MCP_ReadAllPressed(uint8_t addr, uint16_t *value)
{
    uint16_t all = 0;
    HAL_StatusTypeDef status;

    if (value == NULL)
    {
        return HAL_ERROR;
    }

    status = MCP_ReadAll(addr, &all);
    if (status != HAL_OK)
    {
        return status;
    }

    *value = (~all) & 0xFFFFU;
    return HAL_OK;
}

void MCP_Init_RST_Pin(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = MCP_RST_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(MCP_RST_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(MCP_RST_PORT, MCP_RST_PIN, GPIO_PIN_SET);
}
