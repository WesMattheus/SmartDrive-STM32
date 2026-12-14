#ifndef INC_MAX7219_H_
#define INC_MAX7219_H_

#include "stm32l4xx_hal.h"
#include "smartdrive_fsm.h"
#include <stdint.h>

// Pinos na NUCLEO-L476RG (D4, D5, D6)
#define MAX7219_DIN_PORT   GPIOB
#define MAX7219_DIN_PIN    GPIO_PIN_5

#define MAX7219_CS_PORT    GPIOB
#define MAX7219_CS_PIN     GPIO_PIN_4

#define MAX7219_CLK_PORT   GPIOB
#define MAX7219_CLK_PIN    GPIO_PIN_10

void MAX7219_Init(void);
void MAX7219_Clear(void);
void MAX7219_DrawBitmap(const uint8_t bitmap[8]);
void MAX7219_ShowState(SD_State_t state, uint8_t blink_phase);

#endif /* INC_MAX7219_H_ */
