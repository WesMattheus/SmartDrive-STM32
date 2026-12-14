#ifndef INC_SMARTDRIVE_FSM_H_
#define INC_SMARTDRIVE_FSM_H_

#include <stdint.h>

#define SD_THRES_ADC_PCT    80U    // Limiar de excesso de velocidade/acelerador (%)
#define SD_THRES_GYRO_DPS   100    // Limiar de manobra brusca (graus/s)
#define SD_ALERT_HOLD_MS    2000U  // Tempo mínimo de exibição do alerta (ms)

typedef enum {
    SD_STATE_NORMAL = 0,
    SD_STATE_EXCESSO,
    SD_STATE_MANOBRA,
    SD_STATE_CRITICO
} SD_State_t;

typedef struct {
    SD_State_t state;
    uint8_t accel_pct;
    uint32_t alert_count;
    uint32_t alert_until_ms;
} SD_Context_t;

void SD_FSM_Init(SD_Context_t *ctx);
SD_State_t SD_FSM_Update(SD_Context_t *ctx, uint8_t adc_raw,
                         int32_t dps_x, int32_t dps_y, int32_t dps_z,
                         uint32_t now_ms);
const char* SD_FSM_StateName(SD_State_t state);

#endif /* INC_SMARTDRIVE_FSM_H_ */
