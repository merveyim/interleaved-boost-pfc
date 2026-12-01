/**
  ******************************************************************************
  * @file    protection.c
  * @brief   OVP / UVP / OCP / UVLO / OVLO + LED status indicators
  *
  *  Tüm karşılaştırmalar ham ADC değerleri üzerinden yapılır (hızlı).
  *  Fault sonrası ~1 s bekleme ile otomatik kurtarma denenir.
  *  OCP 3 kez tekrarlanırsa kalıcı kilitleme (LATCHED) → butonla reset.
  ******************************************************************************
  */
#include "protection.h"

/* ================================================================== */
void Protection_Init(Prot_Handle_t *h)
{
    h->state          = PROT_STATE_OK;
    h->fault_source   = PROT_FAULT_NONE;
    h->recovery_timer = 0;
    h->ocp_count      = 0;
    h->closed_loop    = 0;
}

/* ================================================================== */
void Protection_Check(Prot_Handle_t *h,
                      uint16_t vout_raw, uint16_t vin_raw,
                      uint16_t il1_raw,  uint16_t il2_raw)
{
    /* Skip checks if already faulted or latched */
    if (h->state == PROT_STATE_FAULT || h->state == PROT_STATE_LATCHED)
        return;

    uint8_t fault = PROT_FAULT_NONE;

    /* ---- Over-Voltage Protection ---- */
    if (vout_raw > PROT_OVP_THRESH) {
        fault |= PROT_FAULT_OVP;
    }

    /* ---- Under-Voltage Protection (only in closed loop) ---- */
    if (h->closed_loop && vout_raw < PROT_UVP_THRESH) {
        fault |= PROT_FAULT_UVP;
    }

    /* ---- Over-Current Protection (either leg) ---- */
    if (il1_raw > PROT_OCP_THRESH || il2_raw > PROT_OCP_THRESH) {
        fault |= PROT_FAULT_OCP;
        h->ocp_count++;

        /* Permanent latch after too many OCP events */
        if (h->ocp_count >= PROT_OCP_MAX_COUNT) {
            h->state        = PROT_STATE_LATCHED;
            h->fault_source = fault;
            return;
        }
    }

    /* ---- Under-Voltage Lock-Out (input too low) ---- */
    if (vin_raw < PROT_UVLO_THRESH && vin_raw > 50) {
        /* vin_raw > 50: ignore near-zero readings during ZCD */
        fault |= PROT_FAULT_UVLO;
    }

    /* ---- Over-Voltage Lock-Out (input too high) ---- */
    if (vin_raw > PROT_OVLO_THRESH) {
        fault |= PROT_FAULT_OVLO;
    }

    /* ---- Apply fault ---- */
    if (fault != PROT_FAULT_NONE) {
        h->state          = PROT_STATE_FAULT;
        h->fault_source   = fault;
        h->recovery_timer = PROT_RECOVERY_COUNT;
    }
}

/* ================================================================== */
void Protection_TryRecovery(Prot_Handle_t *h)
{
    if (h->state != PROT_STATE_FAULT) return;

    if (h->recovery_timer > 0) {
        h->recovery_timer--;
    } else {
        /* Auto-recover: clear fault, let main loop restart */
        h->state        = PROT_STATE_OK;
        h->fault_source = PROT_FAULT_NONE;
    }
}

/* ================================================================== */
void Protection_ClearLatch(Prot_Handle_t *h)
{
    /* Called when user presses PA0 (blue button) */
    h->state          = PROT_STATE_OK;
    h->fault_source   = PROT_FAULT_NONE;
    h->ocp_count      = 0;
    h->recovery_timer = 0;
}

/* ================================================================== */
void Protection_UpdateLEDs(const Prot_Handle_t *h, uint8_t pll_locked,
                           uint8_t calibrated, uint8_t closed_loop)
{
    /* All LEDs off first */
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GREEN_PIN  |
                                     LED_ORANGE_PIN |
                                     LED_RED_PIN    |
                                     LED_BLUE_PIN, GPIO_PIN_RESET);

    if (h->state == PROT_STATE_FAULT || h->state == PROT_STATE_LATCHED) {
        /* Red = fault */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_RED_PIN, GPIO_PIN_SET);
    }
    else if (!calibrated || !pll_locked) {
        /* Blue = calibration / PLL lock pending */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_BLUE_PIN, GPIO_PIN_SET);
    }
    else if (closed_loop) {
        /* Green = closed-loop running */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
    }
    else {
        /* Orange = soft-start or waiting */
        HAL_GPIO_WritePin(LED_GPIO_PORT, LED_ORANGE_PIN, GPIO_PIN_SET);
    }
}

/* ================================================================== */
Prot_State_t Protection_GetState(const Prot_Handle_t *h)
{
    return h->state;
}
