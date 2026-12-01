/**
  ******************************************************************************
  * @file    adc.h
  * @brief   ADC1+ADC2 dual regular simultaneous mode with DMA
  ******************************************************************************
  */
#ifndef ADC_H
#define ADC_H

#include "stm32f4xx_hal.h"

/* ---- ADC Electrical Parameters ---- */
#define ADC_VREF            3.3f
#define ADC_MAX_VAL         4095.0f

/* ---- Conversion Coefficients (ADC counts → physical) ---- */
#define ADC_IL_COEFF        (3.0f  / 2234.0f)   /* 2234 counts = 3 A  */
#define ADC_VOUT_COEFF      (40.0f / 1825.0f)    /* 1825 counts = 40 V */
#define ADC_VIN_COEFF       (36.8f / 1598.0f)    /* 1598 counts ≈ 26 V peak */

/* ---- Calibration ---- */
#define ADC_CAL_SAMPLES     1000U   /* Offset calibration sample count */

/* ---- Dual-mode DMA buffer layout ----
 * dma_buf[0] = (ADC2_Rank1 << 16) | ADC1_Rank1 = (IL2 << 16) | IL1
 * dma_buf[1] = (ADC2_Rank2 << 16) | ADC1_Rank2 = (Vin << 16) | Vout
 */

/* ---- Handle ---- */
typedef struct {
    ADC_HandleTypeDef *hadc1;        /* Master */
    ADC_HandleTypeDef *hadc2;        /* Slave  */
    DMA_HandleTypeDef *hdma_adc;

    volatile uint32_t dma_buf[2];   /* Circular DMA target */

    /* Raw values (offset-corrected) */
    volatile uint16_t il1_raw;
    volatile uint16_t il2_raw;
    volatile uint16_t vout_raw;
    volatile uint16_t vin_raw;

    /* Converted physical values */
    volatile float il1;
    volatile float il2;
    volatile float vout;
    volatile float vin;

    /* Sensor pin voltages (0–3.3 V, for monitoring) */
    volatile float il1_pin_v;
    volatile float il2_pin_v;
    volatile float vout_pin_v;
    volatile float vin_pin_v;

    /* Offset calibration (current sensors only) */
    int32_t  il1_offset_acc;
    int32_t  il2_offset_acc;
    int16_t  il1_offset;
    int16_t  il2_offset;
    uint16_t cal_count;
    uint8_t  calibrated;
} ADC_Handle_t;

/* ---- API ---- */
void    ADC_Init(ADC_Handle_t *h, ADC_HandleTypeDef *hadc1, ADC_HandleTypeDef *hadc2, DMA_HandleTypeDef *hdma);
void    ADC_Start(ADC_Handle_t *h);
void    ADC_ProcessData(ADC_Handle_t *h);
uint8_t ADC_IsCalibrated(const ADC_Handle_t *h);

#endif /* ADC_H */
