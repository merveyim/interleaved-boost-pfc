/**
  ******************************************************************************
  * @file    protection.h
  * @brief   OVP / UVP / OCP / UVLO / OVLO protection + LED status
  ******************************************************************************
  */
#ifndef PROTECTION_H
#define PROTECTION_H

#include "stm32f4xx_hal.h"

/* ---- Protection Thresholds (raw ADC counts) ---- */
#define PROT_OVP_THRESH     1460U       /* Vout > 32 V  */
#define PROT_UVP_THRESH     1232U       /* Vout < 27 V  (closed-loop only) */
#define PROT_OCP_THRESH     2234U       /* IL   > 3 A   */
#define PROT_UVLO_THRESH    800U        /* Vin  < 13 Vac */
#define PROT_OVLO_THRESH    1289U       /* Vin  > 21 Vac */

/* ---- Recovery ---- */
#define PROT_RECOVERY_COUNT     100000U /* ~1 s at 10 µs ISR rate */
#define PROT_OCP_MAX_COUNT      3U      /* Permanent latch after N OCP events */

/* ---- LED Pins (Discovery board) ---- */
#define LED_GREEN_PIN       GPIO_PIN_12     /* PD12 — running */
#define LED_ORANGE_PIN      GPIO_PIN_13     /* PD13 — soft-start / wait */
#define LED_RED_PIN         GPIO_PIN_14     /* PD14 — fault */
#define LED_BLUE_PIN        GPIO_PIN_15     /* PD15 — calibration / PLL */
#define LED_GPIO_PORT       GPIOD

/* ---- Protection State ---- */
typedef enum {
    PROT_STATE_OK = 0,
    PROT_STATE_FAULT,
    PROT_STATE_LATCHED
} Prot_State_t;

/* ---- Fault Source (bitmask) ---- */
typedef enum {
    PROT_FAULT_NONE  = 0x00,
    PROT_FAULT_OVP   = 0x01,
    PROT_FAULT_UVP   = 0x02,
    PROT_FAULT_OCP   = 0x04,
    PROT_FAULT_UVLO  = 0x08,
    PROT_FAULT_OVLO  = 0x10,
    PROT_FAULT_BKIN  = 0x20
} Prot_Fault_t;

/* ---- Handle ---- */
typedef struct {
    Prot_State_t state;
    uint8_t      fault_source;      /* Bitmask of active faults */
    uint32_t     recovery_timer;    /* Countdown to auto-recovery */
    uint8_t      ocp_count;         /* Cumulative OCP events */
    uint8_t      closed_loop;       /* Set to 1 when in closed loop (enables UVP) */
} Prot_Handle_t;

/* ---- API ---- */
void    Protection_Init(Prot_Handle_t *h);
void    Protection_Check(Prot_Handle_t *h,
                         uint16_t vout_raw, uint16_t vin_raw,
                         uint16_t il1_raw,  uint16_t il2_raw);
void    Protection_TryRecovery(Prot_Handle_t *h);
void    Protection_ClearLatch(Prot_Handle_t *h);
void    Protection_UpdateLEDs(const Prot_Handle_t *h, uint8_t pll_locked,
                              uint8_t calibrated, uint8_t closed_loop);
Prot_State_t Protection_GetState(const Prot_Handle_t *h);

#endif /* PROTECTION_H */
