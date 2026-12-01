/**
  ******************************************************************************
  * @file    adc.c
  * @brief   ADC1 + ADC2 dual regular simultaneous mode with DMA
  *
  *  Dual mode yapısı:
  *    ADC1 (Master): CH10 (IL1), CH3 (Vout)   — Rank 1, 2
  *    ADC2 (Slave) : CH2  (IL2), CH11 (Vin)   — Rank 1, 2
  *    DMA2 Stream0 Ch0 → Common Data Register (CDR) → dma_buf[2]
  *
  *  Tetikleme:
  *    TIM1_CH3 (CCR3=1), center-aligned valley yakınında sabit nokta.
  *
  *  Kalibrasyon:
  *    İlk 1000 örnekte akım sensörü DC offset'i ölçülür (Vout/Vin yok).
  ******************************************************************************
  */
#include "adc.h"

/* ================================================================== */
/*                         INITIALISATION                             */
/* ================================================================== */
void ADC_Init(ADC_Handle_t *h, ADC_HandleTypeDef *hadc1, ADC_HandleTypeDef *hadc2, DMA_HandleTypeDef *hdma)
{
    h->hadc1    = hadc1;
    h->hadc2    = hadc2;
    h->hdma_adc = hdma;

    /* ---- State init ---- */
    h->il1_offset_acc = 0;
    h->il2_offset_acc = 0;
    h->il1_offset     = 0;
    h->il2_offset     = 0;
    h->cal_count      = 0;
    h->calibrated     = 0;
    h->dma_buf[0]     = 0;
    h->dma_buf[1]     = 0;
}

/* ================================================================== */
/*                       START CONVERSION                             */
/* ================================================================== */
void ADC_Start(ADC_Handle_t *h)
{
    /* Start slave first (ADC2), then master (ADC1) with DMA */
    HAL_ADC_Start(h->hadc2);
    HAL_ADCEx_MultiModeStart_DMA(h->hadc1,
                                  (uint32_t *)h->dma_buf,
                                  2);   /* 2 × 32-bit words */
}

/* ================================================================== */
/*                       DATA PROCESSING                              */
/* ================================================================== */
void ADC_ProcessData(ADC_Handle_t *h)
{
    /*
     * DMA buffer layout (dual-mode CDR):
     *   dma_buf[0] bits [15:0]  = ADC1 Rank1 = IL1
     *   dma_buf[0] bits [31:16] = ADC2 Rank1 = IL2
     *   dma_buf[1] bits [15:0]  = ADC1 Rank2 = Vout
     *   dma_buf[1] bits [31:16] = ADC2 Rank2 = Vin
     */
    uint16_t raw_il1  = (uint16_t)(h->dma_buf[0] & 0xFFFF);
    uint16_t raw_il2  = (uint16_t)((h->dma_buf[0] >> 16) & 0xFFFF);
    uint16_t raw_vout = (uint16_t)(h->dma_buf[1] & 0xFFFF);
    uint16_t raw_vin  = (uint16_t)((h->dma_buf[1] >> 16) & 0xFFFF);

    /* ---- Offset Calibration Phase ---- */
    if (!h->calibrated) {
        h->il1_offset_acc += (int32_t)raw_il1;
        h->il2_offset_acc += (int32_t)raw_il2;
        h->cal_count++;

        if (h->cal_count >= ADC_CAL_SAMPLES) {
            h->il1_offset = (int16_t)(h->il1_offset_acc / ADC_CAL_SAMPLES);
            h->il2_offset = (int16_t)(h->il2_offset_acc / ADC_CAL_SAMPLES);
            h->calibrated = 1;
        }

        /* Provide raw values even during calibration (for protection) */
        h->il1_raw  = raw_il1;
        h->il2_raw  = raw_il2;
        h->vout_raw = raw_vout;
        h->vin_raw  = raw_vin;
        return;
    }

    /* ---- Apply offset correction (current sensors only) ---- */
    int16_t il1_corr = (int16_t)raw_il1 - h->il1_offset;
    int16_t il2_corr = (int16_t)raw_il2 - h->il2_offset;
    if (il1_corr < 0) il1_corr = 0;
    if (il2_corr < 0) il2_corr = 0;

    h->il1_raw  = (uint16_t)il1_corr;
    h->il2_raw  = (uint16_t)il2_corr;
    h->vout_raw = raw_vout;
    h->vin_raw  = raw_vin;

    /* ---- Convert to physical values ---- */
    h->il1  = (float)h->il1_raw  * ADC_IL_COEFF;
    h->il2  = (float)h->il2_raw  * ADC_IL_COEFF;
    h->vout = (float)h->vout_raw * ADC_VOUT_COEFF;
    h->vin  = (float)h->vin_raw  * ADC_VIN_COEFF;

    /* ---- Sensor pin voltages (0–3.3 V, for monitoring) ---- */
    h->il1_pin_v  = (float)raw_il1  * (ADC_VREF / ADC_MAX_VAL);
    h->il2_pin_v  = (float)raw_il2  * (ADC_VREF / ADC_MAX_VAL);
    h->vout_pin_v = (float)raw_vout * (ADC_VREF / ADC_MAX_VAL);
    h->vin_pin_v  = (float)raw_vin  * (ADC_VREF / ADC_MAX_VAL);
}

/* ================================================================== */
uint8_t ADC_IsCalibrated(const ADC_Handle_t *h)
{
    return h->calibrated;
}
