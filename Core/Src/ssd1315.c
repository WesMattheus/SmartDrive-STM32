#include "ssd1315.h"
#include <string.h>

static uint8_t oled_buf[SSD1315_WIDTH * SSD1315_PAGES];

static HAL_StatusTypeDef SSD1315_WriteCmd(I2C_HandleTypeDef *hi2c, uint8_t cmd)
{
    return HAL_I2C_Mem_Write(hi2c, SSD1315_ADDR, 0x00,
                             I2C_MEMADD_SIZE_8BIT, &cmd, 1, SSD1315_TIMEOUT_MS);
}

// Retorna 5 colunas (5x7 pixels) para maiúsculas, dígitos e símbolos básicos
static void SSD1315_GetGlyph(char c, uint8_t out[5])
{
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }

    switch (c) {
        case '0': { uint8_t g[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E}; memcpy(out, g, 5); break; }
        case '1': { uint8_t g[5] = {0x00, 0x42, 0x7F, 0x40, 0x00}; memcpy(out, g, 5); break; }
        case '2': { uint8_t g[5] = {0x62, 0x51, 0x49, 0x49, 0x46}; memcpy(out, g, 5); break; }
        case '3': { uint8_t g[5] = {0x22, 0x41, 0x49, 0x49, 0x36}; memcpy(out, g, 5); break; }
        case '4': { uint8_t g[5] = {0x18, 0x14, 0x12, 0x7F, 0x10}; memcpy(out, g, 5); break; }
        case '5': { uint8_t g[5] = {0x27, 0x45, 0x45, 0x45, 0x39}; memcpy(out, g, 5); break; }
        case '6': { uint8_t g[5] = {0x3E, 0x49, 0x49, 0x49, 0x32}; memcpy(out, g, 5); break; }
        case '7': { uint8_t g[5] = {0x01, 0x71, 0x09, 0x05, 0x03}; memcpy(out, g, 5); break; }
        case '8': { uint8_t g[5] = {0x36, 0x49, 0x49, 0x49, 0x36}; memcpy(out, g, 5); break; }
        case '9': { uint8_t g[5] = {0x26, 0x49, 0x49, 0x49, 0x3E}; memcpy(out, g, 5); break; }
        case 'A': { uint8_t g[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E}; memcpy(out, g, 5); break; }
        case 'B': { uint8_t g[5] = {0x7F, 0x49, 0x49, 0x49, 0x36}; memcpy(out, g, 5); break; }
        case 'C': { uint8_t g[5] = {0x3E, 0x41, 0x41, 0x41, 0x22}; memcpy(out, g, 5); break; }
        case 'D': { uint8_t g[5] = {0x7F, 0x41, 0x41, 0x22, 0x1C}; memcpy(out, g, 5); break; }
        case 'E': { uint8_t g[5] = {0x7F, 0x49, 0x49, 0x49, 0x41}; memcpy(out, g, 5); break; }
        case 'F': { uint8_t g[5] = {0x7F, 0x09, 0x09, 0x09, 0x01}; memcpy(out, g, 5); break; }
        case 'G': { uint8_t g[5] = {0x3E, 0x41, 0x49, 0x49, 0x3A}; memcpy(out, g, 5); break; }
        case 'H': { uint8_t g[5] = {0x7F, 0x08, 0x08, 0x08, 0x7F}; memcpy(out, g, 5); break; }
        case 'I': { uint8_t g[5] = {0x00, 0x41, 0x7F, 0x41, 0x00}; memcpy(out, g, 5); break; }
        case 'J': { uint8_t g[5] = {0x20, 0x40, 0x41, 0x3F, 0x01}; memcpy(out, g, 5); break; }
        case 'K': { uint8_t g[5] = {0x7F, 0x08, 0x14, 0x22, 0x41}; memcpy(out, g, 5); break; }
        case 'L': { uint8_t g[5] = {0x7F, 0x40, 0x40, 0x40, 0x40}; memcpy(out, g, 5); break; }
        case 'M': { uint8_t g[5] = {0x7F, 0x02, 0x0C, 0x02, 0x7F}; memcpy(out, g, 5); break; }
        case 'N': { uint8_t g[5] = {0x7F, 0x04, 0x08, 0x10, 0x7F}; memcpy(out, g, 5); break; }
        case 'O': { uint8_t g[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E}; memcpy(out, g, 5); break; }
        case 'P': { uint8_t g[5] = {0x7F, 0x09, 0x09, 0x09, 0x06}; memcpy(out, g, 5); break; }
        case 'Q': { uint8_t g[5] = {0x3E, 0x41, 0x51, 0x21, 0x5E}; memcpy(out, g, 5); break; }
        case 'R': { uint8_t g[5] = {0x7F, 0x09, 0x19, 0x29, 0x46}; memcpy(out, g, 5); break; }
        case 'S': { uint8_t g[5] = {0x26, 0x49, 0x49, 0x49, 0x32}; memcpy(out, g, 5); break; }
        case 'T': { uint8_t g[5] = {0x01, 0x01, 0x7F, 0x01, 0x01}; memcpy(out, g, 5); break; }
        case 'U': { uint8_t g[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F}; memcpy(out, g, 5); break; }
        case 'V': { uint8_t g[5] = {0x1F, 0x20, 0x40, 0x20, 0x1F}; memcpy(out, g, 5); break; }
        case 'W': { uint8_t g[5] = {0x3F, 0x40, 0x38, 0x40, 0x3F}; memcpy(out, g, 5); break; }
        case 'X': { uint8_t g[5] = {0x63, 0x14, 0x08, 0x14, 0x63}; memcpy(out, g, 5); break; }
        case 'Y': { uint8_t g[5] = {0x07, 0x08, 0x70, 0x08, 0x07}; memcpy(out, g, 5); break; }
        case 'Z': { uint8_t g[5] = {0x61, 0x51, 0x49, 0x45, 0x43}; memcpy(out, g, 5); break; }
        case ':': { uint8_t g[5] = {0x00, 0x36, 0x36, 0x00, 0x00}; memcpy(out, g, 5); break; }
        case '-': { uint8_t g[5] = {0x08, 0x08, 0x08, 0x08, 0x08}; memcpy(out, g, 5); break; }
        case '.': { uint8_t g[5] = {0x00, 0x60, 0x60, 0x00, 0x00}; memcpy(out, g, 5); break; }
        case '/': { uint8_t g[5] = {0x20, 0x10, 0x08, 0x04, 0x02}; memcpy(out, g, 5); break; }
        default:  { memset(out, 0x00, 5); break; }
    }
}

HAL_StatusTypeDef SSD1315_Init(I2C_HandleTypeDef *hi2c)
{
    HAL_Delay(50);

    const uint8_t init_seq[] = {
        0xAE,       // Display OFF
        0x20, 0x02, // Page Addressing Mode
        0xB0,       // Page 0
        0xC8,       // COM Output Scan Direction remapped
        0x00, 0x10, // Coluna inicial 0
        0x40,       // Start Line 0
        0x81, 0x7F, // Contraste médio
        0xA1,       // Segment Re-map
        0xA6,       // Display normal (não invertido)
        0xA8, 0x3F, // Multiplex 1/64
        0xA4,       // Exibe conteúdo da RAM
        0xD3, 0x00, // Offset vertical 0
        0xD5, 0x80, // Clock divide
        0xD9, 0x22, // Pre-charge
        0xDA, 0x12, // COM pins
        0xDB, 0x20, // VCOMH
        0x8D, 0x14, // Charge Pump ON
        0xAF        // Display ON
    };

    for (uint32_t i = 0; i < sizeof(init_seq); i++) {
        HAL_StatusTypeDef st = SSD1315_WriteCmd(hi2c, init_seq[i]);
        if (st != HAL_OK) {
            return st;
        }
    }

    SSD1315_Clear();
    return SSD1315_Update(hi2c);
}

void SSD1315_Clear(void)
{
    memset(oled_buf, 0x00, sizeof(oled_buf));
}

void SSD1315_DrawString(uint8_t x, uint8_t page, const char *str)
{
    if (page >= SSD1315_PAGES) {
        return;
    }

    uint8_t glyph[5];
    while (*str && (x + 6 <= SSD1315_WIDTH)) {
        SSD1315_GetGlyph(*str++, glyph);
        uint16_t idx = (uint16_t)page * SSD1315_WIDTH + x;
        memcpy(&oled_buf[idx], glyph, 5);
        oled_buf[idx + 5] = 0x00; // 1 pixel de espaçamento
        x += 6;
    }
}

HAL_StatusTypeDef SSD1315_Update(I2C_HandleTypeDef *hi2c)
{
    for (uint8_t page = 0; page < SSD1315_PAGES; page++) {
        if (SSD1315_WriteCmd(hi2c, (uint8_t)(0xB0 + page)) != HAL_OK) return HAL_ERROR;
        if (SSD1315_WriteCmd(hi2c, 0x00) != HAL_OK) return HAL_ERROR;
        if (SSD1315_WriteCmd(hi2c, 0x10) != HAL_OK) return HAL_ERROR;

        HAL_StatusTypeDef st = HAL_I2C_Mem_Write(hi2c, SSD1315_ADDR, 0x40,
                                                 I2C_MEMADD_SIZE_8BIT,
                                                 &oled_buf[page * SSD1315_WIDTH],
                                                 SSD1315_WIDTH,
                                                 SSD1315_TIMEOUT_MS);
        if (st != HAL_OK) {
            return st;
        }
    }
    return HAL_OK;
}
