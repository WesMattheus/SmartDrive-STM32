#ifndef INC_GPS_NMEA_H_
#define INC_GPS_NMEA_H_

#include "stm32l4xx_hal.h"
#include <stdint.h>

#define GPS_LINE_MAX_LEN 100

typedef struct {
    uint8_t fix_valid;      // 1 = 'A' (Active/Fix válido), 0 = 'V' (Void/Sem fix)
    char utc_time[12];      // hhmmss.ss
    char lat[16];           // ddmm.mmmm
    char lat_dir;           // 'N' ou 'S'
    char lon[16];           // dddmm.mmmm
    char lon_dir;           // 'E' ou 'W'
    char speed_knots[10];   // Velocidade em nós
    uint32_t sentences_rx;  // Contador de frases $GPRMC recebidas
} GPS_Data_t;

void GPS_Init(UART_HandleTypeDef *huart);
void GPS_RxCallback(UART_HandleTypeDef *huart);
void GPS_Process(void);
void GPS_GetData(GPS_Data_t *out);

#endif /* INC_GPS_NMEA_H_ */
