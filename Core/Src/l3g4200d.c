#include "l3g4200d.h"

HAL_StatusTypeDef L3G4200D_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t who_am_i = 0;
    HAL_StatusTypeDef status;

    // 1. Verifica identidade do chip (deve retornar 0xD3)
    status = HAL_I2C_Mem_Read(hi2c, L3G4200D_ADDR, L3G4200D_REG_WHO_AM_I,
                              I2C_MEMADD_SIZE_8BIT, &who_am_i, 1, L3G4200D_TIMEOUT_MS);
    if (status != HAL_OK || who_am_i != L3G4200D_WHO_AM_I_VAL) {
        return HAL_ERROR;
    }

    // 2. CTRL_REG1 = 0x0F -> Modo Normal, 100 Hz ODR, eixos X, Y e Z habilitados
    uint8_t ctrl1 = 0x0F;
    status = HAL_I2C_Mem_Write(hi2c, L3G4200D_ADDR, L3G4200D_REG_CTRL_REG1,
                               I2C_MEMADD_SIZE_8BIT, &ctrl1, 1, L3G4200D_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    // 3. CTRL_REG4 = 0x00 -> Escala de ±250 dps (8.75 mdps/LSB)
    uint8_t ctrl4 = 0x00;
    status = HAL_I2C_Mem_Write(hi2c, L3G4200D_ADDR, L3G4200D_REG_CTRL_REG4,
                               I2C_MEMADD_SIZE_8BIT, &ctrl4, 1, L3G4200D_TIMEOUT_MS);
    return status;
}

HAL_StatusTypeDef L3G4200D_ReadRaw(I2C_HandleTypeDef *hi2c, L3G4200D_RawData_t *data)
{
    uint8_t buf[6] = {0};

    // Bit 7 (0x80) em 1 ativa o auto-incremento para ler 0x28..0x2D de uma vez
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(hi2c, L3G4200D_ADDR,
                                                (L3G4200D_REG_OUT_X_L | 0x80),
                                                I2C_MEMADD_SIZE_8BIT, buf, 6,
                                                L3G4200D_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    data->x = (int16_t)((buf[1] << 8) | buf[0]);
    data->y = (int16_t)((buf[3] << 8) | buf[2]);
    data->z = (int16_t)((buf[5] << 8) | buf[4]);

    return HAL_OK;
}
