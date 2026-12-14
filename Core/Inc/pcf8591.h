#ifndef INC_PCF8591_H_
#define INC_PCF8591_H_

#include "stm32l4xx_hal.h"
#include <stdint.h>

#define PCF8591_ADDR        (0x48 << 1)
#define PCF8591_TIMEOUT_MS  100

typedef enum {
    PCF8591_CH0 = 0x00, // Geralmente LDR (sensor de luz) no módulo azul
    PCF8591_CH1 = 0x01, // Geralmente Termistor
    PCF8591_CH2 = 0x02, // Entrada externa livre
    PCF8591_CH3 = 0x03  // Geralmente Potenciômetro (trimpot azul)
} PCF8591_Channel_t;

HAL_StatusTypeDef PCF8591_ReadChannel(I2C_HandleTypeDef *hi2c, PCF8591_Channel_t ch, uint8_t *value);
HAL_StatusTypeDef PCF8591_ReadAll(I2C_HandleTypeDef *hi2c, uint8_t values[4]);

#endif /* INC_PCF8591_H_ */
