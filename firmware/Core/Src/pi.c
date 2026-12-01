/**
  ******************************************************************************
  * @file    pi.c
  * @brief   PI Controller with anti-windup (clamping)
  *
  *  Anti-windup mantığı:
  *    Çıkış saturasyona ulaştığında integral birikimi dondurulur.
  *    Bu sayede PWM duty %95'e dayandığında integratör şişmez.
  ******************************************************************************
  */
#include "pi.h"

/* ------------------------------------------------------------------ */
void PI_Init(PI_Controller_t *pi, float Kp, float Ki, float Ts,
             float out_min, float out_max)
{
    pi->Kp       = Kp;
    pi->Ki       = Ki;
    pi->Ts       = Ts;
    pi->integral = 0.0f;
    pi->output   = 0.0f;
    pi->out_min  = out_min;
    pi->out_max  = out_max;
}

/* ------------------------------------------------------------------ */
float PI_Update(PI_Controller_t *pi, float error)
{
    /* Proportional term */
    float p_term = pi->Kp * error;

    /* Tentative integral update */
    float i_new = pi->integral + pi->Ki * pi->Ts * error;

    /* Tentative output */
    float out = p_term + i_new;

    /* Clamp output & apply anti-windup */
    if (out > pi->out_max) {
        out = pi->out_max;
        /* Only freeze integral — don't let it grow further */
        if (error > 0.0f) {
            i_new = pi->integral;   /* keep old value */
        }
    } else if (out < pi->out_min) {
        out = pi->out_min;
        if (error < 0.0f) {
            i_new = pi->integral;
        }
    }

    pi->integral = i_new;
    pi->output   = out;
    return out;
}

/* ------------------------------------------------------------------ */
void PI_Reset(PI_Controller_t *pi)
{
    pi->integral = 0.0f;
    pi->output   = 0.0f;
}
