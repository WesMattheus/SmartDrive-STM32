#include "max7219.h"

// Ícones 8x8 para cada estado do SmartDrive
static const uint8_t ICON_NORMAL[8] = {
    0x00, 0x01, 0x02, 0x04, 0x88, 0x50, 0x20, 0x00 // ✓
};

static const uint8_t ICON_EXCESSO[8] = {
    0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x18, 0x18 // !
};

static const uint8_t ICON_MANOBRA[8] = {
    0x08, 0x0C, 0x3E, 0x6C, 0x68, 0x60, 0x60, 0x60 // ↱
};

static const uint8_t ICON_CRITICO[8] = {
    0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81 // X
};

static const uint8_t ICON_BLANK[8] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static void MAX7219_SendByte(uint8_t byte)
{
    for (int i = 7; i >= 0; i--)
    {
        HAL_GPIO_WritePin(MAX7219_CLK_PORT, MAX7219_CLK_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MAX7219_DIN_PORT, MAX7219_DIN_PIN,
                          (byte & (1 << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MAX7219_CLK_PORT, MAX7219_CLK_PIN, GPIO_PIN_SET);
    }
}

static void MAX7219_WriteReg(uint8_t reg, uint8_t data)
{
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_RESET);
    MAX7219_SendByte(reg);
    MAX7219_SendByte(data);
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_SET);
}

void MAX7219_Init(void)
{
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(MAX7219_CLK_PORT, MAX7219_CLK_PIN, GPIO_PIN_RESET);

    MAX7219_WriteReg(0x0F, 0x00); // Display test: OFF
    MAX7219_WriteReg(0x09, 0x00); // Decode mode: OFF (modo matriz)
    MAX7219_WriteReg(0x0B, 0x07); // Scan limit: todas as 8 linhas
    MAX7219_WriteReg(0x0A, 0x03); // Brilho baixo/médio (economiza corrente no USB)
    MAX7219_WriteReg(0x0C, 0x01); // Shutdown: OFF (operação normal)

    MAX7219_Clear();
}

void MAX7219_Clear(void)
{
    MAX7219_DrawBitmap(ICON_BLANK);
}

void MAX7219_DrawBitmap(const uint8_t bitmap[8])
{
    for (uint8_t row = 0; row < 8; row++)
    {
        MAX7219_WriteReg((uint8_t)(row + 1), bitmap[row]);
    }
}

void MAX7219_ShowState(SD_State_t state, uint8_t blink_phase)
{
    switch (state)
    {
        case SD_STATE_NORMAL:
            MAX7219_DrawBitmap(ICON_NORMAL);
            break;
        case SD_STATE_EXCESSO:
            MAX7219_DrawBitmap(ICON_EXCESSO);
            break;
        case SD_STATE_MANOBRA:
            MAX7219_DrawBitmap(ICON_MANOBRA);
            break;
        case SD_STATE_CRITICO:
            MAX7219_DrawBitmap(blink_phase ? ICON_CRITICO : ICON_BLANK);
            break;
        default:
            MAX7219_Clear();
            break;
    }
}
