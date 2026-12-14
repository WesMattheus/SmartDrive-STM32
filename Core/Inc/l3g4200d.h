#ifndef INC_L3G4200D_H_
#define INC_L3G4200D_H_

#include "stm32l4xx_hal.h"
#include <stdint.h>

#define L3G4200D_ADDR           (0x69 << 1) // Troque para (0x68 << 1) se o scanner mostrou 0x68
#define L3G4200D_TIMEOUT_MS     100

#define L3G4200D_REG_WHO_AM_I   0x0F
#define L3G4200D_WHO_AM_I_VAL   0xD3
#define L3G4200D_REG_CTRL_REG1  0x20
#define L3G4200D_REG_CTRL_REG4  0x23
#define L3G4200D_REG_OUT_X_L    0x28

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} L3G4200D_RawData_t;

HAL_StatusTypeDef L3G4200D_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef L3G4200D_ReadRaw(I2C_HandleTypeDef *hi2c, L3G4200D_RawData_t *data);

#endif /* INC_L3G4200D_H_ */
