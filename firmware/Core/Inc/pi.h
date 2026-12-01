/**
  ******************************************************************************
  * @file    pi.h
  * @brief   PI Controller with anti-windup for IPFC control
  ******************************************************************************
  */
#ifndef PI_H
#define PI_H

#include "stm32f4xx_hal.h"

/* ---- PI Controller Structure ---- */
typedef struct {
    float Kp;           /* Proportional gain */
    float Ki;           /* Integral gain */
    float Ts;           /* Sampling period [s] */
    float integral;     /* Integral accumulator */
    float output;       /* Controller output */
    float out_min;      /* Output lower limit */
    float out_max;      /* Output upper limit */
} PI_Controller_t;

/* ---- Function Prototypes ---- */
void  PI_Init(PI_Controller_t *pi, float Kp, float Ki, float Ts,
              float out_min, float out_max);
float PI_Update(PI_Controller_t *pi, float error);
void  PI_Reset(PI_Controller_t *pi);

#endif /* PI_H */
