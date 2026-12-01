/**
  ******************************************************************************
  * @file    pll.c
  * @brief   Software PLL — grid synchronization via zero-crossing detection
  *
  *  Çalışma prensibi:
  *    1. Vin ADC değeri ZCD eşiğini yükselen kenarla geçtiğinde ZCD tespit edilir.
  *    2. İki ardışık ZCD arası süre (yarım periyot) ölçülür.
  *    3. Ölçülen süreye göre omega düzeltilir → frekans kilidi sağlanır.
  *    4. theta her 10 µs'de omega×Ts kadar artırılır, |sin(theta)| üretilir.
  *    5. Ardışık 10 ZCD'nin ±%5 tolerans içinde olması → PLL kilitli.
  ******************************************************************************
  */
#include "pll.h"
#include <math.h>

/* ================================================================== */
void PLL_Init(PLL_Handle_t *hpll)
{
    hpll->theta              = 0.0f;
    hpll->omega              = PLL_OMEGA_NOM;
    hpll->sin_abs            = 0.0f;

    hpll->vin_prev           = 0;
    hpll->zcd_rising         = 0;
    hpll->sample_counter     = 0;
    hpll->measured_half_period = PLL_NOMINAL_HALF_PERIOD;

    hpll->lock_counter       = 0;
    hpll->locked             = 0;
}

/* ================================================================== */
void PLL_Update(PLL_Handle_t *hpll, uint16_t vin_raw)
{
    hpll->sample_counter++;

    /* ---- Zero-Crossing Detection (rising edge) ---- */
    if (hpll->vin_prev < PLL_ZCD_THRESHOLD &&
        vin_raw        >= PLL_ZCD_THRESHOLD)
    {
        hpll->zcd_rising = 1;

        /* Measure half-period (samples between successive rising ZCDs) */
        uint32_t measured = hpll->sample_counter;
        hpll->sample_counter = 0;

        if (measured > 500 && measured < 1500) {
            /* Sanity check: 50 Hz half-period ≈ 1000 samples @10 µs */
            hpll->measured_half_period = measured;

            /* Correct omega based on measured period
             * True half-period in seconds = measured × Ts
             * omega = pi / half_period_s                                */
            float half_period_s = (float)measured * PLL_TS;
            hpll->omega = PLL_PI / half_period_s;

            /* Reset phase to 0 at each rising ZCD for hard sync */
            hpll->theta = 0.0f;

            /* ---- Lock Detection ---- */
            float ratio = (float)measured / (float)PLL_NOMINAL_HALF_PERIOD;
            if (ratio > (1.0f - PLL_LOCK_TOLERANCE) &&
                ratio < (1.0f + PLL_LOCK_TOLERANCE))
            {
                if (hpll->lock_counter < PLL_LOCK_CYCLES) {
                    hpll->lock_counter++;
                }
                if (hpll->lock_counter >= PLL_LOCK_CYCLES) {
                    hpll->locked = 1;
                }
            } else {
                hpll->lock_counter = 0;
                hpll->locked       = 0;
            }
        }
    } else {
        hpll->zcd_rising = 0;
    }

    hpll->vin_prev = vin_raw;

    /* ---- Phase Accumulator ---- */
    hpll->theta += hpll->omega * PLL_TS;
    if (hpll->theta >= PLL_TWO_PI) {
        hpll->theta -= PLL_TWO_PI;
    }

    /* ---- |sin(θ)| Output ---- */
    hpll->sin_abs = fabsf(sinf(hpll->theta));
}

/* ================================================================== */
float PLL_GetSinAbs(const PLL_Handle_t *hpll)
{
    return hpll->sin_abs;
}

/* ================================================================== */
uint8_t PLL_IsLocked(const PLL_Handle_t *hpll)
{
    return hpll->locked;
}
