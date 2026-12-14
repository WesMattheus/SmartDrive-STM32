#include "pcf8591.h"

HAL_StatusTypeDef PCF8591_ReadChannel(I2C_HandleTypeDef *hi2c, PCF8591_Channel_t ch, uint8_t *value)
{
    HAL_StatusTypeDef status;
    uint8_t ctrl_byte = (uint8_t)(ch & 0x03);
    uint8_t rx_buf[2] = {0};

    // Seleciona o canal ADC
    status = HAL_I2C_Master_Transmit(hi2c, PCF8591_ADDR, &ctrl_byte, 1, PCF8591_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    // Lê 2 bytes: rx_buf[0] é da conversão anterior, rx_buf[1] é a leitura atual
    status = HAL_I2C_Master_Receive(hi2c, PCF8591_ADDR, rx_buf, 2, PCF8591_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    *value = rx_buf[1];
    return HAL_OK;
}

HAL_StatusTypeDef PCF8591_ReadAll(I2C_HandleTypeDef *hi2c, uint8_t values[4])
{
    HAL_StatusTypeDef status;
    uint8_t ctrl_byte = 0x04; // Bit 2 = 1 (Auto-Increment habilitado a partir do CH0)
    uint8_t rx_buf[5] = {0};  // 1 dummy byte + 4 canais

    status = HAL_I2C_Master_Transmit(hi2c, PCF8591_ADDR, &ctrl_byte, 1, PCF8591_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    status = HAL_I2C_Master_Receive(hi2c, PCF8591_ADDR, rx_buf, 5, PCF8591_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    values[0] = rx_buf[1];
    values[1] = rx_buf[2];
    values[2] = rx_buf[3];
    values[3] = rx_buf[4];

    return HAL_OK;
}
