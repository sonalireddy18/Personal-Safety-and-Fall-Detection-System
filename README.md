# Personal Safety and Fall Detection System

## Overview

This Personal Safety Device is an emergency response and a wearable designed for vulnerable individuals in high-risk or isolated environments. Built on the ESP32-C3 architecture, the system combines kinematic impact monitoring with real-time PPG vitals to detect genuine physical trauma while eliminating false positives. Upon verifying an emergency, the node broadcasts structured, multi-channel frequency-hopping (FHSS) LoRa packets to a base station equipped with an offensive disorientation strobe.

---

## Features

* **Dual-Layer Fall Verification**: Combines free-fall acceleration tracking ($< 0.50\text{ g}$) and peak impact detection ($> 2.20\text{ g}$) with a 20-second biometric confirmation window.
* **Continuous Photoplethysmography (PPG)**: Processes real-time pulse and Heart Rate Variability (HRV) using the MAX30102 sensor.
* **Frequency-Hopping Spread Spectrum (FHSS)**: Broadcasts SOS bursts across three 433 MHz channels (433.0 MHz, 433.4 MHz, 433.8 MHz) to prevent RF jamming and signal degradation.
* **Dynamic Offense Strobe**: Variable-frequency defensive beacon (8 Hz to 18 Hz sweep) on the receiver to signal location and deter external threats.
* **Electromagnetic Interference (EMI) Mitigation**: Receiver automatically silences PWM strobe circuits during packet decoding to minimize power rail ripple and RF noise floor.

---

## Tech Stack

* **Microcontrollers**: ESP32-C3 SuperMini (RISC-V architecture)
* **Sensors**: MPU6050 (6-DOF IMU), MAX30102 / MAX30105 (Pulse Oximeter & PPG Heart-Rate Sensor)
* **RF Transceiver**: Semtech SX1278 LoRa Module (433 MHz SPI)
* **Development Platform**: PlatformIO / VS Code (C++ / Arduino Core)
* **Libraries**: `sandeepmistry/LoRa`, `sparkfun/SparkFun MAX3010x Pulse and Proximity Sensor Library`, `Wire`, `SPI`

---

## Architecture / How It Works

```
[ MPU6050 IMU ]       --> [ Freefall < 0.5g + Impact > 2.2g ]
                                     │
                                     ▼
[ MAX30102 Pulse ]    --> [ Valid Heartbeat / HRV Drop ]
                                     │
                                     ▼
                        [ Dual-Confirmation Logic ]
                                     │
                                     ▼
                      [ 3-Pulse FHSS LoRa Broadcast ]
                       (433.0 -> 433.4 -> 433.8 MHz)
                                     │
                                     ▼ (RF 433MHz)
                       [ Base Station Scanner Node ]
                                     │
                 ┌───────────────────┴───────────────────┐
                 ▼                                       ▼
       [ Auto-Mute Strobe (EMI) ]             [ Serial Telemetry / Alert ]

```

1. **Kinematic Stage**: The transmitter continuously polls the MPU6050 via Fast I2C (400 kHz). A fall trigger is armed if total acceleration drops below $0.50\text{ g}$ and an impact exceeding $2.20\text{ g}$ follows within $800\text{ ms}$.
2. **Biometric Stage**: The node enters a 20-second validation state to read infrared PPG data from the MAX30102.
3. **Emergency Broadcast**: If vitals confirm distress, the transmitter steps through three discrete frequencies, transmitting a structured SOS packet at each hop with a 200 ms pulse spacing.
4. **Reception & Decoding**: The receiver hops channels every $80\text{ ms}$. When a preamble is detected, it freezes the strobe to eliminate high-frequency switching noise on the shared $3.3\text{V}$ rail, processes payload telemetry, and reports signal RSSI.

---

## Project Structure

```text
drift-detectives/
├── receiver/
│   ├── src/
│   │   └── main.cpp
│   └── platformio.ini
├── transmitter/
│   ├── src/
│   │   └── main.cpp
│   └── platformio.ini
├── docs/
│   ├── images/
│   │   ├── system_schematic.png
│   │   └── hardware_rig.jpg
│   └── media/
│       └── emergency_demo.gif
├── .gitignore
└── README.md

```

---

## Installation

### Prerequisites

* [PlatformIO IDE](https://platformio.org/) installed in VS Code.
* Git installed locally.

### Clone and Setup

```bash
git clone https://github.com/your-username/drift-detectives.git
cd drift-detectives

```

### Dependency Configuration

Add the required libraries to each node's `platformio.ini`:

```ini
; platformio.ini (Transmitter)
[env:esp32-c3-supermini]
platform = espressif32
board = esp32-c3-supermini
framework = arduino
monitor_speed = 115200
lib_deps =
    sandeepmistry/LoRa@^0.8.0
    sparkfun/SparkFun MAX3010x Pulse and Proximity Sensor Library@^1.1.2

; platformio.ini (Receiver)
[env:esp32-c3-supermini]
platform = espressif32
board = esp32-c3-supermini
framework = arduino
monitor_speed = 115200
lib_deps =
    sandeepmistry/LoRa@^0.8.0

```

---

## Usage

1. Connect the **Transmitter ESP32-C3** to your workstation via USB-C.
2. Build and flash the transmitter firmware:
```bash
pio run -d transmitter --target upload

```


3. Connect the **Receiver ESP32-C3** and flash its firmware:
```bash
pio run -d receiver --target upload

```


4. Open the Serial Monitor on both ports at `115200 baud`.
5. Toggle the hardware switch on Pin 2 of the receiver to activate the defensive strobe sweep.
6. Trigger an impact event on the transmitter to initiate the automated FHSS dispatch.

---

## Example

### Transmitter Serial Console

```text
========================================
            DRIFT DETECTIVES            
         LIVE MONITORING ACTIVE          
========================================
LoRa Status: [ ONLINE ] LoRa 433MHz Active.
STATUS: [ ONLINE ] MPU6050 Active.
STATUS: [ ONLINE ] MAX30102 Active.

>> Warning: Unusual motion...
----------------------------------------
!!! IMPACT DETECTED: WAITING FOR VITALS !!!
----------------------------------------
>BPM: 134.50|g

************************************************
!! EMERGENCY DETECTED: DUAL SENSOR CONFIRMED !!
STATUS: INITIATING FREQUENCY HOPPING (FHSS) SOS...
************************************************
>> Transmitting Pulse 1 | Tuned Freq: 433.0 MHz
>> Transmitting Pulse 2 | Tuned Freq: 433.4 MHz
>> Transmitting Pulse 3 | Tuned Freq: 433.8 MHz

```

### Receiver Serial Console

```text
Scanning... [433.0 MHz] | Strobe: ON
Scanning... [433.4 MHz] | Strobe: ON

/*****************************************/
  INCOMING SOS ON CHANNEL: 433.4 MHz
DECODED PAYLOAD:
[ DRIFT DETECTIVES ALARM ]
LVL  : CRITICAL (TIER 1)
TYPE : KINEMATIC IMPACT + HRV DROP
UID  : HARINI (DD-001)
TEL  : +91-XXXXXXXXXX
LOC  : ZONE A (2-3 KM)
FREQ : 433.4 MHz [FHSS]
CMD  : >> DISPATCH PARAMEDICS <<
-----------------------------------------
RSSI: -58 dBm
/*****************************************/

```

---

## Design Decisions

* **ESP32-C3 Pin Allocation**: Shared SPI pins (`SCK: 4`, `MISO: 5`, `MOSI: 6`, `SS: 7`) maximize board layout efficiency, while dedicated I2C pins (`SDA: 2`, `SCL: 3`) isolate sensor bus traffic.
* **Dual-Verification Gating**: Standard fall detectors create false alarms during everyday drops or aggressive movement. Requiring an optical PPG reading within 20 seconds of an impact ensures help is summoned only during real emergencies.
* **Multi-Channel Bursting**: Instead of relying on a single static frequency that could experience localized narrowband interference, the transmitter sends the payload across three distinct bands in sequence.

---

## Challenges & Solutions

| Challenge | Root Cause | Solution Implemented |
| --- | --- | --- |
| **High Receiver Packet Loss** | Rapid LED strobing induced voltage ripple on the shared $3.3\text{V}$ rail, desensitizing the SX1278 receiver. | Added an asynchronous `receiveLock` flag that immediately disables the strobe on packet preamble detection. |
| **I2C Bus Contention** | High sampling rates on both the MPU6050 and MAX30102 created bus stalls. | Increased I2C clock frequency to Fast Mode ($400\text{ kHz}$) and staggered sensor polling cycles in software. |
| **Channel Synchronization Drift** | Asynchronous transmitter-receiver clocks led to missed packets across channel hops. | Tuned receiver dwell time to $80\text{ ms}$ while spacing transmitter burst pulses by $200\text{ ms}$ to guarantee channel overlap. |

---

## Testing & Benchmarking

* **Impact Range**: Reliably triggers at $\ge 2.20\text{ g}$ following a free-fall drop from $> 0.5\text{ m}$.
* **Biometric Accuracy**: Optical pulse detection achieves $< \pm 4\text{ BPM}$ variance against standard reference monitors.
* **Transmission Range**: Achieved reliable signal reception ($> -95\text{ dBm RSSI}$) across a $1.8\text{ km}$ line-of-sight path using standard $433\text{ MHz}$ helical antennas.
  
---

## What I Learned

* Designing non-blocking hardware control loops without relying on long `delay()` functions.
* Managing board-level RF interference generated by rapid load switching and high-speed bus lines.
* Tuning low-power sub-GHz radio links to balance packet airtime against channel hopping responsiveness.
