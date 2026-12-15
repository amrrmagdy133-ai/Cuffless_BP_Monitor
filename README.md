# Cuffless Blood Pressure Monitor

**ECG + PPG = Pulse Transit Time (PTT) using ESP32**

ESP32-based cuffless blood pressure monitor that estimates blood pressure from Pulse Transit Time, streaming data over BLE to the CardioPTT app (Windows & Android).

> ⚠️ **Disclaimer:** Educational prototype only. It gives an estimate and is **not** a medical device.

---

## 📑 Table of Contents

1. [Project Overview](#-project-overview)
2. [Features](#-features)
3. [Key Specifications](#-key-specifications)
4. [Hardware Components](#-hardware-components)
5. [Pin Configuration](#-pin-configuration)
6. [System Operation](#-system-operation)
7. [Calibration](#-calibration)
8. [Software & Tools](#-software--tools)
9. [Safety Notes](#-safety-notes)
10. [Repository Contents](#-repository-contents)
11. [Future Improvements](#-future-improvements)
12. [Academic Information](#-academic-information)
13. [Project Team](#-project-team)

---

## 📌 Project Overview

Instead of an inflatable cuff, this device measures the **Pulse Transit Time (PTT)**: the delay between the ECG R-peak (recorded with an **AD8232**) and the arrival of the pulse wave at the fingertip (recorded as a PPG with a **MAX30102**).

The **ESP32-S NodeMCU** streams time-aligned ECG and PPG packets over Bluetooth Low Energy (BLE) to the **CardioPTT app**, which filters the signals, computes HR, SpO2, HRV and PTT, and converts PTT to estimated systolic/diastolic pressure after a personal calibration against a reference cuff.

**Key principle:** higher pressure → faster pulse wave → shorter PTT.

---

## ✨ Features

- Single-lead ECG acquisition at 250 Hz (3 electrodes: RA, LA, RL)
- PPG acquisition at 100 Hz (IR + Red LEDs)
- ECG and PPG stamped on one shared microsecond clock
- BLE streaming (NimBLE) every 40 ms
- Live ECG/PPG waveforms with PTT marker in the app
- Heart rate, SpO2, HRV (RMSSD) and PTT calculation
- Per-user calibration: `BP = a + b × PTT`
- 10-beat moving average with MAD outlier rejection
- Lead-off detection with buzzer alert
- Session history and CSV export
- Arabic / English interface

---

## 📊 Key Specifications

| Item | Value |
|------|-------|
| Controller | ESP32-S NodeMCU (dual core, 240 MHz, 3.3 V logic) |
| ECG channel | AD8232, gain 1100, 0.5–40 Hz, 12-bit ADC, 250 Hz |
| PPG channel | MAX30102, IR + Red, 18-bit, 100 samples/s, I2C 0x57 |
| Wireless | BLE (device name: `CardioPTT`) |
| Outputs | SYS / DIA, PTT, HR, SpO2, HRV |
| PTT valid window | 100 – 450 ms |
| BP model | Per-user linear regression (3+ cuff readings) |
| Timing sensitivity | ≈ 0.5 mmHg per 1 ms of PTT error |
| Power | USB 5 V (power bank / battery laptop), ≈ 65–150 mA |

---

## 🔧 Hardware Components

| Component | Qty | Function |
|-----------|-----|----------|
| ESP32-S NodeMCU | 1 | Main controller |
| AD8232 ECG module + cable | 1 | ECG front-end |
| Ag/AgCl electrodes | 1 pack | ECG contact |
| MAX30102 module | 1 | PPG finger sensor |
| Active buzzer (3.3 V) | 1 | Audible alerts |
| Breadboard and wires | 1 set | Assembly |

**Estimated cost:** about USD 21–39

---

## 📍 Pin Configuration

| Component | Signal | ESP32 Pin |
|-----------|--------|-----------|
| AD8232 | OUTPUT (ECG) | GPIO34 |
| AD8232 | LO- | GPIO35 |
| AD8232 | LO+ | GPIO32 |
| AD8232 | SDN | 3V3 |
| MAX30102 | SDA | GPIO21 |
| MAX30102 | SCL | GPIO22 |
| MAX30102 | VIN | 3V3 |
| Buzzer | (+) | GPIO25 |

---

## ⚙️ System Operation

1. The ESP32 samples the ECG (250 Hz) and reads the MAX30102 FIFO (100 Hz).
2. Both signals are batched and sent over BLE as binary notifications.
3. The app filters the signals and detects the R-peak (Pan–Tompkins) and the PPG pulse foot (second derivative).
4. `PTT = t_foot − t_R`. Beats outside 100–450 ms are discarded.
5. A 10-beat average is converted to SYS/DIA using the user's calibration.
6. If leads are off or no finger is detected, the app alerts the user and the buzzer beeps.

---

## 🎯 Calibration

1. Seat the user and rest for 5 minutes, arm at heart level.
2. Connect to `CardioPTT` over BLE and wait for clean ECG and PPG traces.
3. In the **Calibrate** tab, capture the live PTT and enter the simultaneous cuff SYS/DIA values.
4. Repeat in at least 3 different states (rest, after light exercise, recovery).
5. Tap **Fit & Save Calibration**.

Repeat calibration when electrode placement changes or after several days.

---

## 💻 Software & Tools

- C++ (Arduino framework for ESP32)
- NimBLE-Arduino library
- SparkFun MAX3010x library
- Flutter / Dart (CardioPTT app)
- SQLite (calibration and session storage)

**Companion app:** [CardioPTT](https://github.com/amrrmagdy133-ai/CardioPTT)

---

## 🛡️ Safety Notes

- Power the ESP32 only from a USB power bank or a battery-powered laptop while electrodes are on the body.
- Use fresh Ag/AgCl electrodes on clean, dry skin.
- The prototype is not certified under IEC 60601-1.
- Do not use for diagnosis or treatment decisions.

---

## 📁 Repository Contents

| File | Description |
|------|-------------|
| `CardioPTT_Firmware.ino` | ESP32 firmware (Arduino framework) |
| `Cuffless_BP_Monitor_Report_v11.pdf` | Full technical report |
| `README.md` | Project documentation |

---

## 🚀 Future Improvements

- External 16-bit ADC (ADS1115) for a cleaner ECG
- Second PPG site (ear or toe) to separate PEP from arterial transit time
- Custom PCB and enclosure with a finger rest

---

## 🎓 Academic Information

**Higher Technological Institute (H.T.I.)**

Department of Electronics & Communications Engineering

- Course: Microprocessor (EEC 214), Group 1
- Supervisor: Prof. Mohamed Torda
- Academic Year: 2026–2027

---

## 👥 Project Team

| Name | ID |
|------|----|
| Amr Magdy Mohamed | 20230654 |
| Eslam Elsayed Ali Mohamed | 20160225 |
| Omar Mohamed Helmy | 20230080 |
| Abdulrahman Mohamed Abdou | 20230098 |
