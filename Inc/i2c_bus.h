#pragma once
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define I2C_LOCK_TIMEOUT_MS  200U

extern I2C_HandleTypeDef hi2c1;
extern SemaphoreHandle_t xI2CMutex;
extern TaskHandle_t xRecoveryTaskHandle;

void MX_I2C1_Init(void);
BaseType_t I2C_Lock(TickType_t timeout);
void I2C_Unlock(void);
HAL_StatusTypeDef I2C_IsReady(uint8_t addr, uint32_t trials, uint32_t timeout);
HAL_StatusTypeDef I2C_MemWrite(uint8_t addr, uint16_t reg, uint8_t *data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef I2C_MemRead(uint8_t addr, uint16_t reg, uint8_t *data, uint16_t size, uint32_t timeout);
void vRecoveryTask(void *pvParameters);