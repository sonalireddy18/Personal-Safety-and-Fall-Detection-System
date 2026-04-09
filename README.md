# Personal-Safety-Device
An internet-independent, wearable emergency system designed to detect physical threats and medical crises using multi-sensor fusion and long-range RF communication.

## Overview
Traditional safety apps rely on active user participation and stable cellular networks. This project removes those dependencies by using **autonomous detection logic** (motion + vitals) and **offline LoRa communication** to ensure alerts are sent even if the user is unconscious or in a network dead zone.

## Tech Stack
* **Microcontroller:** ESP32-C3 (Super Mini)
* **Sensors:** MPU6050 (6-Axis IMU), MAX30102 (Pulse Oximetry/HRV)
* **Communication:** SX1278 LoRa Module (433MHz)
* **Actuators:** 3W COB LED (Strobe) + PT4115 Driver
* **Firmware:** C++ / PlatformIO
* **Hardware Control:** I2C, PWM, GPIO Interrupts, FHSS

## Key Features
* **Sensor Fusion Logic:** Uses a "Confidence Gating" mechanism to confirm threats. It differentiates between a "fall" and a "sudden sit-down" by cross-referencing 6-axis impact data with abnormal Heart Rate Variability (HRV) patterns.
* **Resilient Communication:** Implements a rhythmic SOS beacon using **Frequency Hopping Spread Spectrum (FHSS)** principles. Each pulse hops to a new frequency per a pre-shared rhythmic key to prevent signal jamming.
* **Neuro-Visual Deterrence:** Drives a 3W COB LED modulated via PWM (8-18 Hz) to induce the **Bucha Effect**, a non-violent method to disorient attackers through high-intensity rhythmic strobe patterns.
* **Zero-Weight Security:** Achieves professional-grade deterrence and automated alerting without relying on internet, towers, or infrastructure.

## System Flow
1.  **Detection:** ESP32-C3 polls I2C data from MPU6050 and MAX30102.
2.  **Validation:** Logic flags a "free-fall spike + high-impact" sequence followed by total motionlessness and abnormal pulse.
3.  **Trigger:** Automatic LoRa broadcast + Offensive strobe activation.
4.  **Response:** Receiver reconstructs the temporal sequence across frequencies to verify the SOS.

## Project Status: Work in Progress
The core firmware is currently under active development.
* [x] Basic sensor integration (I2C)
* [x] LoRa point-to-point communication
* [ ] Refinement of fall detection algorithms (Current focus)
* [ ] Optimization of battery life via deep sleep modes

## Installation & Usage
This project is built using **PlatformIO**.
1. Clone the repository:
   ```bash
   git clone [https://github.com/sonalireddy18/personal-safety-device.git](https://github.com/sonalireddy18/personal-safety-device.git)
