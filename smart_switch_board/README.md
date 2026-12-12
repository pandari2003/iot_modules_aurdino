# projects

<img width="1536" height="1024" alt="Smart Touch Switch Board Concept" src="https://github.com/user-attachments/assets/b62f0205-c155-4b1f-8d65-e9e31501d655" />

<img width="1919" height="1079" alt="Screenshot 2026-12-12 054817" src="https://github.com/user-attachments/assets/1e8a8a1c-1f01-4d91-8621-c005848ef62e" />


# ⚡ Smart IoT Load & Fan Automation Controller (ESP32 + Cloud Sync)

An intelligent, hybrid IoT power management and home/industrial automation system built on the **ESP32-S3/C3** architecture. This firmware bridges physical wall switches, a local embedded web dashboard, and real-time cloud synchronization via **Firebase Realtime Database**, complete with hardware-level current sensing and overload protection.

---

## 🚀 Executive Summary (Value Proposition)
Traditional smart switches fail when internet connectivity drops, lack granular speed control for inductive loads (fans), and offer no built-in circuit protection. 

This solution solves all three challenges in a single, cost-effective microcontroller footprint:
* **Zero-Latency Hybrid Control:** Seamless synchronization across physical tactile switches, local Wi-Fi web UI, and global cloud access.
* **Granular PWM Speed Control:** 8-bit PWM hardware control with 4-step tactile presets for up to 2 variable-speed fans/motors.
* **Active Overload Protection:** Integrated real-time current monitoring (ACS712) with an automated 2.0A safety cutoff to prevent electrical fires and appliance damage.
* **Conflict-Free State Synchronization:** Custom queue management and debounce delays prevent race conditions between local manual overrides and cloud commands.

---

## 🏗️ System Architecture & How It Works

The system operates on a **3-Layer Hybrid Architecture**:

### 1. Edge Hardware Layer (ESP32 Firmware)
* **8 Independent Load Channels (`OUT_L1` – `OUT_L8`):** Controls lights, relays, or appliances via digital GPIO pins paired with 8 physical push-buttons (`BTN_L1` – `BTN_L8`).
* **2 PWM Fan Controllers (`OUT_F1`, `OUT_F2`):** Uses ESP32 LEDC hardware PWM (`5kHz`, `8-bit resolution`, `0–255` duty cycle) paired with physical step buttons (`BTN_F1`, `BTN_F2`) that cycle through 4 speed presets (`0%`, `25%`, `50%`, `75%`, `100%`).
* **Safety & Current Sensing (`SENSOR_PIN`):** Continuously samples an **ACS712 (5A)** Hall-effect current sensor via the 12-bit ADC (`0–4095`). If current draw exceeds `CURRENT_LIMIT` (`2.0A`), `overloadActive` triggers to protect the circuit.

### 2. State Synchronization & Anti-Conflict Engine
To prevent the cloud database from overwriting a user's physical button press (and vice versa), the firmware implements a custom state-management pipeline:
* **Local Priority Lock (`LOCAL_CONTROL_DELAY`):** When a physical button is pressed, `localControlActive` temporarily pauses cloud polling so the hardware state takes immediate precedence.
* **Outbound Update Queue (`UpdateQueue`):** Local state changes are pushed into a FIFO queue (`queue[10]`) and transmitted asynchronously to Firebase via HTTPS `PUT` requests, ensuring no button presses are lost during network latency.
* **Fast JSON Polling (`firebaseReadFast`):** Fetches the entire `/device.json` state tree in a single HTTP `GET` payload and parses it using `ArduinoJson` (`StaticJsonDocument<512>`), updating all 8 relays and 2 PWM channels simultaneously.

### 3. Cloud & User Interface Layer
* **Embedded Web Server (`WebServer`):** The ESP32 serves a responsive, dark-mode HTML5/CSS3 control panel directly from flash memory (`PROGMEM` raw literal).
* **Real-Time Cloud Backend:** Integrates the **Firebase JS SDK (v10.7.1)** directly into the web interface, allowing users to toggle switches and adjust fan sliders from anywhere in the world with real-time database persistence.

---

## 📌 Hardware Pinout Configuration

| Function | GPIO Pins | Description |
| :--- | :--- | :--- |
| **Relay / Load Outputs (1–8)** | `38, 37, 36, 35, 39, 40, 41, 42` | Digital outputs driving relay modules or TRIACs |
| **Physical Load Buttons (1–8)** | `17, 18, 8, 3, 16, 15, 7, 6` | Active-LOW tactile wall switch inputs |
| **PWM Fan Outputs (1–2)** | `1, 21` | 5kHz 8-bit PWM signals for fan speed controllers |
| **Physical Fan Buttons (1–2)** | `4, 5` | Cycles fan speed across 4 discrete steps |
| **Current Sensor (ACS712)** | `0` (ADC) | Analog input monitoring real-time load amperage |

---

## 🛠️ Tech Stack
* **Microcontroller:** ESP32 Series (ESP32-S3 / C3 compatible)
* **Firmware Framework:** C++ / Arduino Core for ESP32
* **Libraries:** `WiFi.h`, `WiFiClientSecure.h`, `HTTPClient.h`, `WebServer.h`, `ArduinoJson.h`
* **Frontend:** HTML5, CSS3 Grid, Vanilla ES6 JavaScript
* **Cloud & Database:** Google Firebase Realtime Database (REST API + JS Modular SDK)

---

## 📈 Roadmap & Scalability (For Investors)
* [ ] **MQTT / Server-Sent Events (SSE):** Upgrade REST polling to persistent TLS streams for sub-50ms global response times and 80% lower bandwidth usage.
* [ ] **Energy Analytics Dashboard:** Log historical wattage and kWh consumption per channel to the cloud for AI-driven energy-saving recommendations.
* [ ] **Matter / HomeKit / Alexa Integration:** Expose endpoints for native voice-assistant ecosystems.
* [ ] **Custom PCB & UL/CE Certification:** Transition from modular dev-boards to a single-DIN rail / wall-box form factor ready for mass manufacturing.
