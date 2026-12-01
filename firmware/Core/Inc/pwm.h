/**
  ******************************************************************************
  * @file    pwm.h
  * @brief   TIM1 PWM driver — 100 kHz center-aligned, 2-ch interleaved
  ******************************************************************************
  */
#ifndef PWM_H
#define PWM_H

#include "stm32f4xx_hal.h"

/* ---- Timer Parameters ---- */
#define PWM_TIM_CLK         168000000U  /* APB2 timer clock */
#define PWM_ARR             839U        /* 168 MHz / (2×839) ≈ 100 kHz center-aligned */
#define PWM_DUTY_MIN        42U         /* ~5 % */
#define PWM_DUTY_MAX        798U        /* ~95 % */

/* ---- Soft-Start ---- */
#define SOFTSTART_STEP          1U      /* Duty increment per step */
#define SOFTSTART_PERIOD_COUNT  10U     /* Steps between increments (every 10 ISR calls) */
#define SOFTSTART_VOUT_THRESH   1278U   /* ~28.0 V in ADC counts — handoff to closed loop */

/* ---- Fault Recovery ---- */
#define FAULT_RECOVERY_DELAY    100000U /* ISR ticks (~1 s) before auto-retry */
#define FAULT_MAX_RETRIES       3U      /* Retries before permanent latch */

/* ---- GPIO Pins (directly configured, not via CubeMX) ---- */
/* PE9  = TIM1_CH1  (PWM leg 1)  */
/* PE11 = TIM1_CH2  (PWM leg 2)  */
/* PE15 = TIM1_BKIN (fault input) */

/* ---- PWM State Machine ---- */
typedef enum {
    PWM_STATE_STOPPED = 0,
    PWM_STATE_SOFTSTART,
    PWM_STATE_RUNNING,
    PWM_STATE_FAULT
} PWM_State_t;

/* ---- Handle ---- */
typedef struct {
    TIM_HandleTypeDef *htim1;
    PWM_State_t  state;
    uint16_t     duty1;
    uint16_t     duty2;
    uint16_t     ss_duty;           /* Current soft-start duty */
    uint16_t     ss_counter;        /* Soft-start period counter */
    uint32_t     fault_timer;       /* Recovery countdown */
    uint8_t      fault_count;       /* Consecutive fault count */
} PWM_Handle_t;

/* ---- API ---- */
void        PWM_Init(PWM_Handle_t *h, TIM_HandleTypeDef *htim);
void        PWM_Start(PWM_Handle_t *h);
void        PWM_Stop(PWM_Handle_t *h);
void        PWM_SetDuty(PWM_Handle_t *h, uint16_t d1, uint16_t d2);
void        PWM_SoftStartStep(PWM_Handle_t *h);
void        PWM_FaultHandler(PWM_Handle_t *h);
void        PWM_TryRecovery(PWM_Handle_t *h);
void        PWM_ClearFault(PWM_Handle_t *h);
PWM_State_t PWM_GetState(const PWM_Handle_t *h);

#endif /* PWM_H */
