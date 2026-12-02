# Arduino MQ-3 Digital Breathalyzer

> **Course Project:** Electronic Circuits & Data Transmission in Medical Equipment — **Lodz University of Technology** (Winter 2025)  
> **Authors:** Alessandro Zambon, Piotr Grzelak | **Supervisor:** Prof. Robert Olbrycht  
> **Full Laboratory Report:** [`Breathalyzer_Laboratory_Report.pdf`](./docs/Breathalyzer_Laboratory_Report.pdf)

---

## Overview

Embedded firmware and lab documentation for a **portable Arduino-based Blood Alcohol Content (BAC) breathalyzer** built with an **MQ-3 Tin Dioxide ($\text{SnO}_2$) gas sensor**, a **`74HC595` shift-register 4-digit 7-segment display**, and a **Common-Anode PWM RGB LED** status indicator.

### Design Overview
- **Shift-Register Display Multiplexing:** Driving the 4-digit 7-segment module via a **`74HC595`** reduces required microcontroller pins from 12+ down to **3 digital lines** (`SCLK=4`, `RCLK=5`, `DIO=6`).
- **PWM RGB Traffic-Light Feedback:** Uses one Common-Anode RGB LED driven via hardware PWM (`9, 10, 11`) instead of a discrete 5-LED bar, indicating **Green** (`< 0.20 ‰`), **Orange** (`0.20–0.50 ‰`), and **Red** (`>= 0.50 ‰`).
- **Non-Blocking Loop:** `millis()` timing separates 2-second ADC reads and UART logging from continuous 7-segment multiplexing so the display does not flicker.

---

## System Architecture & Pinout

```mermaid
flowchart LR
    A["MQ-3 Gas Sensor<br/>(SnO2 + 33 Ohm Heater @ 5V)"] -->|Analog Vout -> A0| B["Arduino Uno<br/>10-bit ADC & Conversion"]
    B -->|100-sample R0 Init| C["Voltage Divider &<br/>Power-Law BAC Curve"]
    C -->|Pins 4, 5, 6| D["74HC595 Shift Register<br/>4-Digit 7-Segment Display<br/>(Alternates BAC*100 / Raw ADC)"]
    C -->|PWM Pins 9, 10, 11| E["Common-Anode RGB LED<br/>(Green / Orange / Red)"]
    C -->|UART 9600 bps| F["Serial Monitor Telemetry"]
```

| Component | Signal / Function | Arduino Pin | Notes |
|---|---|---|---|
| **MQ-3 Alcohol Sensor** | `AOUT` (Analog Voltage) | `A0` | Sampled via 10-bit ADC (`0–1023`, `5.0 V` reference) |
| **74HC595 Display Driver** | `SCLK`, `RCLK`, `DIO` | `D4`, `D5`, `D6` | Serialized 4-digit 7-segment multiplexing |
| **RGB LED (Common Anode)** | `Red`, `Green`, `Blue` | `D9`, `D10`, `D11` | Hardware PWM (`255 - val` inverted logic) |

---

## Sensor Physics, Calibration & Thermal Budget

### 1. $\text{SnO}_2$ Sensing & Voltage Divider
In clean air, oxygen adsorbs on the heated $\text{SnO}_2$ layer and keeps sensor resistance ($R_s$) high. Ethanol vapor reacts with adsorbed oxygen and frees conduction electrons, lowering $R_s$ and raising the voltage across the load resistor ($R_L = 10\text{ k}\Omega$):

$$V_{\text{out}} = V_{CC} \cdot \left(\frac{R_L}{R_s + R_L}\right) \implies R_s = \frac{V_{CC} \cdot R_L}{V_{\text{out}}} - R_L$$

### 2. Startup Baseline Calibration & Power-Law Curve
At boot, the sketch averages **100 clean-air ADC readings** (20 ms apart) to estimate baseline resistance $R_0 = R_s / 60.0$ using the MQ-3 datasheet clean-air ratio (`60.0`). Estimated BAC in promils (`g/L`) is then computed as:

$$\text{BAC} = 0.2 \cdot \left(\frac{R_s}{R_0}\right)^{-1.9}$$

Values below `0.02` are clamped to `0.00` to suppress baseline noise, and the reading is multiplied by `100` for integer display (`0.50 ‰` → `50`).

### 3. Heater Power & Thermal Behavior
With a heater coil resistance of $R_{\text{heater}} \approx 33\,\Omega$ at $V = 5\,\text{V}$:

$$P = \frac{V^2}{R} = \frac{5^2}{33} \approx 0.76\,\text{W} \quad (760\,\text{mW}, \; I \approx 150\,\text{mA})$$

The element stabilizes at `40–50 °C` without extra heatsinking, while requiring a clean `5V` supply so heater current does not shift the ADC reference.

---

## Repository Structure

```text
arduino-mq3-breathalyzer/
├── README.md
├── LICENSE
├── .gitignore
├── firmware/
│   └── breathalyzer/
│       └── breathalyzer.ino               # Complete Arduino C++ sketch
└── docs/
    └── Breathalyzer_Laboratory_Report.pdf # Schematic, thermal calculations & lab validation
```

---

## Usage & Limitations

1. Install the `LEDDisplay74HC595` library in the Arduino IDE.
2. Open [`firmware/breathalyzer/breathalyzer.ino`](./firmware/breathalyzer/breathalyzer.ino), select **Arduino Uno**, and upload.
3. Let the MQ-3 heater warm up in clean air before resetting to run the `R0` calibration.
4. **Disclaimer:** Tested qualitatively in the lab with ethanol vapor (hand sanitizer). Because `MQ-3` readings drift with humidity, ambient temperature, and warm-up duration, this build is an educational hardware prototype rather than a calibrated diagnostic or legal instrument.
