# SmartSki — Intelligent Ski Safety & Collision Prevention System

## Overview

SmartSki is an IoT-based ski safety system designed to improve skier safety through real-time telemetry collection, speed monitoring, collision-risk prediction, and emergency notifications.

The system combines wearable embedded devices, a LoRaWAN communication infrastructure, and a centralized application backend to monitor skier movement and identify potentially dangerous situations.

Its primary objective is to provide timely safety warnings while minimizing wearable hardware complexity, power consumption, infrastructure costs, and communication latency.

## Key Features

- **Real-Time Speed Monitoring:** Collects GNSS-based velocity data to identify potentially dangerous skiing speeds.
- **Collision-Risk Prediction:** Analyzes the relative positions, velocities, and movement directions of nearby skiers to estimate collision risk.
- **Wearable Warning System:** Delivers alerts to skiers through vibration motors integrated into their wearable devices.
- **Environmental Safety Alerts:** Distributes weather-related and avalanche warnings obtained from external monitoring systems.
- **Centralized Event Logging:** Records detected safety incidents and relevant telemetry for subsequent analysis.
- **Scalable Communication Infrastructure:** Uses LoRaWAN connectivity and strategically deployed gateways to provide coverage across ski-resort areas.

## System Architecture

SmartSki follows a distributed IoT architecture consisting of three primary layers.

### 1. Wearable Device Layer

Each skier carries a compact embedded device responsible for collecting movement data, transmitting telemetry, and receiving safety notifications.

**Hardware components:**

| Component | Selected Hardware | Purpose |
|---|---|---|
| Microcontroller | STM32C031K6 | Main processing and control |
| GNSS | u-blox MAX-M10S | Position, velocity and time |
| IMU | Bosch BMI270 | Acceleration and angular velocity |
| LoRaWAN Module | RAK3172-T | Wireless communication |
| Vibration Motor | Precision Microdrives 310-101 | Haptic warnings |
| Motor Driver | AO3400A MOSFET | Motor control |
| Battery Management | TI BQ24074 | Li-ion battery charging |
| Voltage Regulator | TI TPS62840 | Power regulation |

The STM32 coordinates sensor acquisition, telemetry processing, packet construction, radio communication, and local alert execution.

### 2. Communication Infrastructure

The communication layer uses a LoRaWAN Star-of-Stars topology.

- **End Devices:** Wearable units transmitting skier telemetry.
- **LoRaWAN Gateways:** Receive wireless packets and forward them through IP backhaul.
- **Network Server:** Manages device communication, packet validation, deduplication, and network-level operations.
- **IP Backhaul:** Connects gateways to the central infrastructure through Ethernet, fiber, or cellular connectivity.

Multiple gateways can receive the same transmission, improving reception reliability and coverage.

### 3. Application and Backend Layer

The backend is responsible for system-level intelligence and safety analysis.

Its responsibilities include:

- Processing incoming telemetry.
- Monitoring individual skier speeds.
- Comparing the movement of nearby skiers.
- Predicting potentially dangerous interactions.
- Generating and distributing safety notifications.
- Processing environmental alerts.
- Storing telemetry and detected incidents.

Collision-risk prediction is performed centrally by the application backend rather than independently by each wearable device.

## Collision-Risk Detection

The system evaluates the movement of multiple skiers to identify potentially dangerous interactions.

The prediction process considers:

1. Current geographical positions.
2. Velocity and direction of movement.
3. Relative distance between skiers.
4. Predicted future positions.
5. Estimated time until potential intersection.

When a potentially dangerous situation is identified, the backend generates a warning and sends it through the LoRaWAN infrastructure to the relevant wearable devices.

The receiving device activates its vibration motor to notify the skier.

## Data Flow

**Telemetry uplink:**

Wearable Sensors → STM32 → LoRaWAN Module → Gateway → Network Server → Application Backend → Database

**Safety notification downlink:**

Application Backend → Network Server → Gateway → LoRaWAN → Wearable Device → Vibration Alert

## Software Architecture

The software is divided into three main development areas.

### Embedded Firmware

Responsible for hardware interaction and wearable-device functionality.

Planned modules:

- GNSS driver
- IMU driver
- LoRaWAN communication interface
- Sensor data processing
- Telemetry packet encoder/decoder
- Alert manager
- Vibration motor driver
- Power management

### Backend

Responsible for centralized processing and
