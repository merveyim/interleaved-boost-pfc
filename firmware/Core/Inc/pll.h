/**
  ******************************************************************************
  * @file    pll.h
  * @brief   Software PLL for grid synchronization — ZCD + |sin(θ)|
  ******************************************************************************
  */
#ifndef PLL_H
#define PLL_H

#include "stm32f4xx_hal.h"

/* ---- Constants ---- */
#define PLL_PI              3.14159265358979f
#define PLL_TWO_PI          (2.0f * PLL_PI)
#define PLL_GRID_FREQ_HZ    50.0f
#define PLL_OMEGA_NOM       (PLL_TWO_PI * PLL_GRID_FREQ_HZ)
#define PLL_TS              0.00001f            /* 10 µs */

#define PLL_ZCD_THRESHOLD   100U                /* ADC counts for ZCD detection */
#define PLL_LOCK_TOLERANCE  0.05f               /* ±5 % period tolerance */
#define PLL_LOCK_CYCLES     10U                 /* Consecutive good ZCDs for lock */

/* Nominal half-period in samples: (1/50Hz) / 2 / 10µs = 1000 */
#define PLL_NOMINAL_HALF_PERIOD  1000U

/* ---- PLL Handle ---- */
typedef struct {
    /* Phase / frequency */
    float    theta;                 /* Phase angle [0, 2π) */
    float    omega;                 /* Angular frequency [rad/s] */
    float    sin_abs;               /* |sin(θ)| output */

    /* ZCD detection */
    uint16_t vin_prev;              /* Previous Vin ADC sample */
    uint8_t  zcd_rising;            /* Rising ZCD flag */
    uint32_t sample_counter;        /* Samples since last ZCD */
    uint32_t measured_half_period;  /* Measured half-period (samples) */

    /* Lock detection */
    uint8_t  lock_counter;          /* Consecutive good ZCD count */
    uint8_t  locked;                /* 1 = locked */
} PLL_Handle_t;

/* ---- API ---- */
void    PLL_Init(PLL_Handle_t *hpll);
void    PLL_Update(PLL_Handle_t *hpll, uint16_t vin_raw);
float   PLL_GetSinAbs(const PLL_Handle_t *hpll);
uint8_t PLL_IsLocked(const PLL_Handle_t *hpll);

#endif /* PLL_H */
