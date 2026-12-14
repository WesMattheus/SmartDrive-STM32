#include "smartdrive_fsm.h"
#include <stdlib.h>

void SD_FSM_Init(SD_Context_t *ctx)
{
    ctx->state = SD_STATE_NORMAL;
    ctx->accel_pct = 0;
    ctx->alert_count = 0;
    ctx->alert_until_ms = 0;
}

SD_State_t SD_FSM_Update(SD_Context_t *ctx, uint8_t adc_raw,
                         int32_t dps_x, int32_t dps_y, int32_t dps_z,
                         uint32_t now_ms)
{
    ctx->accel_pct = (uint8_t)(((uint32_t)adc_raw * 100UL) / 255UL);

    uint8_t over_speed = (ctx->accel_pct >= SD_THRES_ADC_PCT) ? 1 : 0;
    uint8_t harsh_move = (abs((int)dps_x) >= SD_THRES_GYRO_DPS ||
                          abs((int)dps_y) >= SD_THRES_GYRO_DPS ||
                          abs((int)dps_z) >= SD_THRES_GYRO_DPS) ? 1 : 0;

    SD_State_t detected = SD_STATE_NORMAL;

    if (over_speed && harsh_move) {
        detected = SD_STATE_CRITICO;
    } else if (harsh_move) {
        detected = SD_STATE_MANOBRA;
    } else if (over_speed) {
        detected = SD_STATE_EXCESSO;
    }

    if (detected != SD_STATE_NORMAL) {
        // Incrementa o contador apenas na transição de NORMAL para algum alerta
        if (ctx->state == SD_STATE_NORMAL) {
            ctx->alert_count++;
        }
        // Prioriza estado mais grave se já houver um alerta ativo
        if (detected > ctx->state) {
            ctx->state = detected;
        }
        ctx->alert_until_ms = now_ms + SD_ALERT_HOLD_MS;
    } else {
        // Só volta para NORMAL depois que o tempo de retenção expirar
        if (ctx->state != SD_STATE_NORMAL && (int32_t)(now_ms - ctx->alert_until_ms) >= 0) {
            ctx->state = SD_STATE_NORMAL;
        }
    }

    return ctx->state;
}

const char* SD_FSM_StateName(SD_State_t state)
{
    switch (state) {
        case SD_STATE_NORMAL:  return "NORMAL";
        case SD_STATE_EXCESSO: return "EXCESSO";
        case SD_STATE_MANOBRA: return "MANOBRA";
        case SD_STATE_CRITICO: return "CRITICO";
        default:               return "UNKNOWN";
    }
}
