/**
  ******************************************************************************
  * @file    pwm.c
  * @brief   TIM1 — 100 kHz center-aligned PWM, 2-channel interleaved
  *
  *  180° faz farkı yöntemi:
  *    CH1 → PWM Mode 1: puls, üçgen dalganın vadisinde (CNT=0) merkezlenir.
  *    CH2 → PWM Mode 2: puls, üçgen dalganın tepesinde (CNT=ARR) merkezlenir.
  *    Aynı duty için: CCR1 = duty,  CCR2 = ARR − duty.
  *
  *  CH3 → CCR3 = 1: ADC tetikleme (sabit nokta, pine çıkış yok).
  *  BKIN (PE15) → Gate driver FAULT sinyali, active-low.
  ******************************************************************************
  */
#include "pwm.h"

/* ================================================================== */
/*                        INITIALISATION                              */
/* ================================================================== */
void PWM_Init(PWM_Handle_t *h, TIM_HandleTypeDef *htim)
{
    h->htim1 = htim;

    /* ---- State init ---- */
    h->state        = PWM_STATE_STOPPED;
    h->duty1        = 0;
    h->duty2        = 0;
    h->ss_duty      = PWM_DUTY_MIN;
    h->ss_counter   = 0;
    h->fault_timer  = 0;
    h->fault_count  = 0;
}

/* ================================================================== */
/*                           START / STOP                             */
/* ================================================================== */
void PWM_Start(PWM_Handle_t *h)
{
    /* Reset CCR values to minimum for soft-start entry */
    __HAL_TIM_SET_COMPARE(h->htim1, TIM_CHANNEL_1, PWM_DUTY_MIN);
    __HAL_TIM_SET_COMPARE(h->htim1, TIM_CHANNEL_2, PWM_ARR - PWM_DUTY_MIN);

    /* Start PWM on CH1, CH2, and internal CH3 trigger */
    HAL_TIM_PWM_Start(h->htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(h->htim1, TIM_CHANNEL_2);
    HAL_TIM_OC_Start(h->htim1,  TIM_CHANNEL_3);

    /* Main Output Enable (MOE) — required for TIM1 advanced timer */
    __HAL_TIM_MOE_ENABLE(h->htim1);

    h->ss_duty    = PWM_DUTY_MIN;
    h->ss_counter = 0;
    h->state      = PWM_STATE_SOFTSTART;
}

void PWM_Stop(PWM_Handle_t *h)
{
    __HAL_TIM_MOE_DISABLE(h->htim1);
    HAL_TIM_PWM_Stop(h->htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(h->htim1, TIM_CHANNEL_2);
    HAL_TIM_OC_Stop(h->htim1,  TIM_CHANNEL_3);

    h->duty1 = 0;
    h->duty2 = 0;
    if (h->state != PWM_STATE_FAULT) {
        h->state = PWM_STATE_STOPPED;
    }
}

/* ================================================================== */
/*                         DUTY UPDATE                                */
/* ================================================================== */
void PWM_SetDuty(PWM_Handle_t *h, uint16_t d1, uint16_t d2)
{
    /* Clamp */
    if (d1 < PWM_DUTY_MIN) d1 = PWM_DUTY_MIN;
    if (d1 > PWM_DUTY_MAX) d1 = PWM_DUTY_MAX;
    if (d2 < PWM_DUTY_MIN) d2 = PWM_DUTY_MIN;
    if (d2 > PWM_DUTY_MAX) d2 = PWM_DUTY_MAX;

    h->duty1 = d1;
    h->duty2 = d2;

    /* CH1 (PWM Mode 1): CCR1 = duty
     * CH2 (PWM Mode 2): CCR2 = ARR − duty  → same effective duty, 180° shifted */
    __HAL_TIM_SET_COMPARE(h->htim1, TIM_CHANNEL_1, d1);
    __HAL_TIM_SET_COMPARE(h->htim1, TIM_CHANNEL_2, PWM_ARR - d2);
}

/* ================================================================== */
/*                          SOFT START                                */
/* ================================================================== */
void PWM_SoftStartStep(PWM_Handle_t *h)
{
    if (h->state != PWM_STATE_SOFTSTART) return;

    h->ss_counter++;
    if (h->ss_counter >= SOFTSTART_PERIOD_COUNT) {
        h->ss_counter = 0;

        if (h->ss_duty < PWM_DUTY_MAX) {
            h->ss_duty += SOFTSTART_STEP;
        }
        /* Apply same duty to both legs during soft-start */
        PWM_SetDuty(h, h->ss_duty, h->ss_duty);
    }
}

/* ================================================================== */
/*                        FAULT HANDLING                              */
/* ================================================================== */
void PWM_FaultHandler(PWM_Handle_t *h)
{
    /* Called from TIM1 Break ISR or protection module */
    PWM_Stop(h);
    h->state       = PWM_STATE_FAULT;
    h->fault_timer = FAULT_RECOVERY_DELAY;
    h->fault_count++;
}

void PWM_TryRecovery(PWM_Handle_t *h)
{
    if (h->state != PWM_STATE_FAULT) return;
    if (h->fault_count >= FAULT_MAX_RETRIES) return;   /* Latched */

    if (h->fault_timer > 0) {
        h->fault_timer--;
    } else {
        /* Clear break flag and restart */
        __HAL_TIM_CLEAR_FLAG(h->htim1, TIM_FLAG_BREAK);
        h->state = PWM_STATE_STOPPED;  /* Will be restarted by main loop */
    }
}

void PWM_ClearFault(PWM_Handle_t *h)
{
    __HAL_TIM_CLEAR_FLAG(h->htim1, TIM_FLAG_BREAK);
    h->state       = PWM_STATE_STOPPED;
    h->fault_count = 0;
    h->fault_timer = 0;
}

PWM_State_t PWM_GetState(const PWM_Handle_t *h)
{
    return h->state;
}
