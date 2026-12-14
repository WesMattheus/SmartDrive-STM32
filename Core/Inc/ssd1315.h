#ifndef INC_SSD1315_H_
#define INC_SSD1315_H_

#include "stm32l4xx_hal.h"
#include <stdint.h>

#define SSD1315_ADDR        (0x3C << 1)
#define SSD1315_WIDTH       128
#define SSD1315_PAGES       8
#define SSD1315_TIMEOUT_MS  100

HAL_StatusTypeDef SSD1315_Init(I2C_HandleTypeDef *hi2c);
void SSD1315_Clear(void);
void SSD1315_DrawString(uint8_t x, uint8_t page, const char *str);
HAL_StatusTypeDef SSD1315_Update(I2C_HandleTypeDef *hi2c);

#endif /* INC_SSD1315_H_ */
