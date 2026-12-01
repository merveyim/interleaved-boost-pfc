# 200 W Interleaved Boost PFC with Digital Control (STM32)

Two-phase interleaved boost power factor correction (PFC) converter: **85–265 VAC in → 400 VDC out, 200 W**, with an STM32F407-based digital controller. Bachelor's thesis project, Ege University, Department of Electrical & Electronics Engineering (2025–2026).

> [!NOTE]
> This repository is shared to present the work we carried out in our bachelor's thesis project; it was not prepared as a reference design. The dual-loop PI control structure was designed and validated in MATLAB/Simulink. The PCB was manufactured and its sub-circuits were tested step by step. Some errors found during testing were corrected on the board, but these fixes have not yet been applied to the schematic and PCB files in this repository. Implementing the digital control on the hardware could not be completed.
>
> Bu repo, bitirme projemizde yaptığımız çalışmayı göstermek için paylaşılmıştır, referans tasarım olarak hazırlanmamıştır. Çift döngülü PI kontrol yapısı MATLAB/Simulink'te tasarlanmış ve doğrulanmıştır. PCB üretilmiş ve alt devreleri aşama aşama test edilmiştir. Testler sırasında tespit edilen bazı hatalar kart üzerinde düzeltilmiş, ancak bu düzeltmeler repodaki şematik ve PCB dosyalarına henüz işlenmemiştir. Dijital kontrolün donanım üzerinde uygulanması ise tamamlanamamıştır.

> 🇹🇷 Türkçe özet için [aşağıya](#-türkçe-özet) bakın.

<p align="center">
  <img src="docs/images/pcb_3d.jpg" alt="PCB 3D view" height="300">
  &nbsp;
  <img src="docs/images/prototype.jpg" alt="Manufactured prototype" height="300">
</p>

📄 **Thesis poster:** [`docs/poster.pdf`](docs/poster.pdf)

## Project Status

| Stage | Status |
|---|---|
| Topology selection and component sizing | ✅ Done |
| MATLAB/Simulink model with closed-loop control | ✅ Done — PF 0.969–0.9995 across 85–265 VAC in simulation |
| Schematic and 2-layer PCB design (KiCad 9) | ✅ Done |
| PCB manufacturing and assembly | ✅ Done |
| Boost inductors wound and measured (1.626 mH vs. 1.6 mH design) | ✅ Done |
| Auxiliary supplies (12 V, 3.3 V) on hardware | ✅ Verified |
| 180° phase-shifted PWM from STM32 | ✅ Verified on oscilloscope |
| Boost stage bench test | ✅ Done |
| Digital closed-loop control on the prototype | ⚪ Not completed — validated in simulation only |

## Design Specifications

| Parameter | Value |
|---|---|
| Input voltage | 85–265 VAC universal (230 VAC nominal), 50 Hz |
| Output voltage | 400 VDC |
| Output power | 200 W |
| Topology | 2-phase interleaved boost, 180° phase shift |
| Switching frequency | 100 kHz per phase |
| Boost inductance | 1.6 mH per phase (hand-wound toroid, measured 1.626 mH) |
| Output capacitance | 220 µF / 450 V |
| Target power factor | > 0.99 |

## System Overview

```mermaid
flowchart LR
    AC[230 VAC] --> EMI[EMI filter<br/>CM choke, X/Y caps, MOV]
    EMI --> BR[Bridge rectifier<br/>KBU4M]
    BR --> P1[Boost phase 1<br/>L1, S1, D1 · 0°]
    BR --> P2[Boost phase 2<br/>L2, S2, D2 · 180°]
    P1 --> C[220 µF / 450 V]
    P2 --> C
    C --> LOAD[400 VDC load]

    MCU[STM32F407<br/>Voltage PI → Iref<br/>Current PI → duty] -->|PWM 100 kHz| GD[FAN3224<br/>gate driver]
    GD --> P1 & P2
    BR -. Vin .-> MCU
    P1 -. iL1 .-> MCU
    P2 -. iL2 .-> MCU
    C -. Vout .-> MCU
```

**Control strategy (average current mode, dual loop):**
- **Outer voltage loop:** a PI controller compares V<sub>out</sub> with the 400 V reference and sets the current amplitude.
- **Inner current loop:** the current reference is that amplitude × |sin θ| (synchronised to the grid), and a PI controller per phase tracks it by adjusting the duty cycle.
- The two phases are driven 180° apart, so their inductor ripple currents partially cancel at the input.

## Hardware

Key components:

| Function | Part |
|---|---|
| Boost MOSFET | STW15N80K5 (800 V, TO-247) |
| Boost diode | STPSC12065DY (650 V SiC Schottky) |
| Gate driver | FAN3224 (dual, 4 A) |
| Bridge rectifier | KBU4M |
| Signal conditioning | LMC6482 op-amp buffers |
| Hardware protection | LM393 comparators |
| Auxiliary supplies | L7812, AZ1117-3.3 |
| Inrush and surge protection | NTC thermistor, relay, varistor, 4 A fuse |

The power stage and the STM32 control section are physically separated on the board to keep switching noise away from the analog sensing and the MCU.

<p align="center">
  <img src="docs/images/pcb_layout.jpg" alt="PCB layout" width="560">
</p>

## Simulation Results (MATLAB/Simulink)

| Input voltage and current | Input current FFT |
|---|---|
| <img src="docs/images/sim_input_voltage_current.jpg" width="420"> | <img src="docs/images/sim_thd_fft.jpg" width="420"> |

Closed-loop simulation at full load (400 V, 800 Ω load, 0.5 A) across the input range:

| Input voltage | Power factor | Efficiency |
|---|---|---|
| 85 VAC | 0.9995 | 97.0 % |
| 230 VAC | 0.9914 | 98.8 % |
| 265 VAC | 0.9686 | 99.3 % |

- Input current THD at 230 VAC: **5.0 %**
- The output settles at the 400 V reference, and the two phase currents share the load equally.
- *These are simulation results; efficiency was not measured on hardware.*

<details>
<summary>Simulink model</summary>

<img src="docs/images/simulink_model.jpg" alt="Simulink model">
</details>

## Hardware Tests

| Bench setup (boost stage test) | 180° interleaved PWM on the oscilloscope |
|---|---|
| <img src="docs/images/bench_test.jpg" width="420"> | <img src="docs/images/pwm_180deg_scope.jpg" width="300"> |

| Boost inductor measurement (LCR meter: 1625.6 µH) |
|---|
| <img src="docs/images/inductor_measurement.jpg" width="480"> |

## Firmware

STM32CubeIDE project for the STM32F407 in [`firmware/`](firmware/). This is the firmware we developed to carry the simulated control to the hardware.

> [!IMPORTANT]
> Only the PWM generation in this firmware was verified on hardware. The full control code (ADC sampling, PLL, PI loops, protection) has not been verified to work correctly on the prototype.
>
> Bu yazılımda donanım üzerinde yalnızca PWM üretimi doğrulanmıştır. Kontrol kodunun tamamının (ADC örnekleme, PLL, PI döngüleri, korumalar) prototip üzerinde doğru çalıştığı doğrulanamamıştır.


| Module | Function |
|---|---|
| `pwm.c` | TIM1, 100 kHz center-aligned PWM; CH1/CH2 are 180° apart; soft start |
| `adc.c` | ADC1 + ADC2 in dual simultaneous mode with DMA (iL1, iL2, Vin, Vout), triggered by TIM1 |
| `pll.c` | Software PLL that syncs to the grid via zero-crossing detection and generates \|sin θ\| |
| `pi.c` | PI controller with anti-windup clamping |
| `protection.c` | OVP, UVP, OCP, UVLO and OVLO with auto-retry and latch-off |

## Repository Structure

```
interleaved-boost-pfc/
├── hardware/
│   ├── kicad/          KiCad 9 project (schematic + PCB)
│   └── libraries/      Custom symbols/footprints (STW15N80K5, STPSC12065DY, HLK-PM12, CM choke)
├── firmware/           STM32CubeIDE project (STM32F407, not verified on hardware)
├── simulation/
│   ├── ipfc_simulink_model.slx           Simulink model
│   └── ipfc_efficiency_thd_analysis.m    Efficiency and THD analysis script
└── docs/
    ├── poster.pdf     Thesis poster
    └── images/
```

> The schematic and PCB open in **KiCad 9**. Symbols and footprints are embedded in the design files, so no external libraries are needed.

## Team

- **Merve Uysal** — PCB design
- **Ezgi Yüksel**

Advisor: Dr. Hakan Akça, Ege University

## License

© 2026 Merve Uysal and Ezgi Yüksel. All rights reserved. No license is granted to copy, modify, or redistribute the design files, firmware, or documentation in this repository. STM32 HAL/CMSIS drivers in `firmware/Drivers` remain under STMicroelectronics' own licenses.

---

## 🇹🇷 Türkçe Özet

**Dijital Kontrollü Interleaved Boost Güç Faktörü Düzeltme (PFC) Tasarımı.** Ege Üniversitesi Elektrik-Elektronik Mühendisliği bitirme projesi (2025–2026).

- 85–265 VAC girişli (230 VAC nominal), 400 VDC çıkışlı, 200 W gücünde, iki fazlı (180° faz kaydırmalı) interleaved boost PFC dönüştürücü.
- Çift döngülü (gerilim + akım) PI kontrol MATLAB/Simulink'te modellendi. Simülasyonda 230 VAC'de güç faktörü **0,991**, giriş akımı THD değeri **%5,0** elde edildi. 85–265 VAC aralığında güç faktörü 0,969 ile 0,9995 arasında.
- Şematik ve 2 katmanlı PCB KiCad 9'da tasarlandı, kart üretilip dizildi. Boost bobinleri elle sarıldı ve 1,626 mH olarak ölçüldü (tasarım değeri 1,6 mH).
- Donanımda alt devreler aşama aşama test edildi: yardımcı besleme gerilimleri (12 V, 3,3 V), STM32'nin ürettiği 180° kaydırılmış PWM sinyalleri ve boost katı.
- **Durum:** Çift döngülü dijital kontrol simülasyonda doğrulandı. Donanım üzerinde uygulanması tamamlanamadı.
