#include "gps_nmea.h"
#include <string.h>

static UART_HandleTypeDef *gps_huart = NULL;
static uint8_t rx_byte = 0;

static char rx_line[GPS_LINE_MAX_LEN];
static volatile uint8_t rx_idx = 0;

static char ready_line[GPS_LINE_MAX_LEN];
static volatile uint8_t line_ready = 0;

static GPS_Data_t gps_data = {0};

void GPS_Init(UART_HandleTypeDef *huart)
{
    gps_huart = huart;
    rx_idx = 0;
    line_ready = 0;
    memset(&gps_data, 0, sizeof(gps_data));

    // Inicia a recepção não-bloqueante de 1 byte por interrupção
    HAL_UART_Receive_IT(gps_huart, &rx_byte, 1);
}

void GPS_RxCallback(UART_HandleTypeDef *huart)
{
    if (huart != gps_huart) {
        return;
    }

    if (rx_byte == '\n') {
        rx_line[rx_idx] = '\0';
        if (!line_ready && rx_idx > 6) {
            memcpy(ready_line, rx_line, rx_idx + 1);
            line_ready = 1;
        }
        rx_idx = 0;
    } else if (rx_byte != '\r') {
        if (rx_idx < (GPS_LINE_MAX_LEN - 1)) {
            rx_line[rx_idx++] = (char)rx_byte;
        } else {
            rx_idx = 0; // Descarta linha estourada
        }
    }

    // Reativa a interrupção para o próximo byte
    HAL_UART_Receive_IT(gps_huart, &rx_byte, 1);
}

// Extrai o N-ésimo campo separado por vírgula (suporta campos vazios)
static void NMEA_GetField(const char *sentence, uint8_t field_idx, char *out, uint8_t max_len)
{
    uint8_t current = 0;
    uint8_t i = 0;

    while (*sentence && current < field_idx) {
        if (*sentence == ',') {
            current++;
        }
        sentence++;
    }

    while (*sentence && *sentence != ',' && *sentence != '*' && i < (max_len - 1)) {
        out[i++] = *sentence++;
    }
    out[i] = '\0';
}

void GPS_Process(void)
{
    if (!line_ready) {
        return;
    }

    char line_copy[GPS_LINE_MAX_LEN];
    memcpy(line_copy, ready_line, sizeof(line_copy));
    line_ready = 0;

    // Faz o parse apenas de $GPRMC ou $GNRMC
    if (strncmp(line_copy, "$GPRMC,", 7) == 0 || strncmp(line_copy, "$GNRMC,", 7) == 0) {
        char status[4] = {0};
        char dir[4] = {0};

        NMEA_GetField(line_copy, 1, gps_data.utc_time, sizeof(gps_data.utc_time));
        NMEA_GetField(line_copy, 2, status, sizeof(status));
        gps_data.fix_valid = (status[0] == 'A') ? 1 : 0;

        NMEA_GetField(line_copy, 3, gps_data.lat, sizeof(gps_data.lat));
        NMEA_GetField(line_copy, 4, dir, sizeof(dir));
        gps_data.lat_dir = dir[0];

        NMEA_GetField(line_copy, 5, gps_data.lon, sizeof(gps_data.lon));
        NMEA_GetField(line_copy, 6, dir, sizeof(dir));
        gps_data.lon_dir = dir[0];

        NMEA_GetField(line_copy, 7, gps_data.speed_knots, sizeof(gps_data.speed_knots));
        gps_data.sentences_rx++;
    }
}

void GPS_GetData(GPS_Data_t *out)
{
    *out = gps_data;
}
