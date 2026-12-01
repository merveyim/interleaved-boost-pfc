# Firmware — STM32F407 Digital PFC Control

STM32CubeIDE project for the digital control of the interleaved boost PFC.

> [!IMPORTANT]
> **Not verified on hardware.** Only the 180° phase-shifted PWM generation was verified on the prototype with an oscilloscope. The rest of the control code (ADC sampling, PLL, PI loops, protection) has not been verified to work correctly on hardware. The control strategy itself was validated in MATLAB/Simulink (see [`../simulation`](../simulation)).
>
> **Donanımda doğrulanmamıştır.** Prototip üzerinde yalnızca 180° kaydırılmış PWM üretimi osiloskopla doğrulanmıştır. Kontrol kodunun geri kalanının (ADC örnekleme, PLL, PI döngüleri, korumalar) donanımda doğru çalıştığı doğrulanamamıştır. Kontrol yapısı MATLAB/Simulink'te doğrulanmıştır.

| Module | Function | Hardware status |
|---|---|---|
| `Core/Src/pwm.c` | TIM1, 100 kHz center-aligned PWM, CH1/CH2 180° apart, soft start | ✅ PWM verified on oscilloscope |
| `Core/Src/adc.c` | ADC1 + ADC2 dual simultaneous mode with DMA (iL1, iL2, Vin, Vout) | ⚪ Not verified |
| `Core/Src/pll.c` | Grid synchronisation via zero-crossing detection, \|sin θ\| reference | ⚪ Not verified |
| `Core/Src/pi.c` | PI controller with anti-windup | ⚪ Not verified |
| `Core/Src/protection.c` | OVP, UVP, OCP, UVLO, OVLO | ⚪ Not verified |

Open with STM32CubeIDE: *File → Import → Existing Projects into Workspace* → select this folder.
