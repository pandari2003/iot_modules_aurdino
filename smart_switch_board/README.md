# projects

 # 🏠 Home Automation Smart Switch Board – Firebase 4.1

An IoT-based Smart Home Automation System built using ESP32, Firebase, WiFi connectivity, and touch-based switch control. This project allows users to control electrical appliances remotely and monitor their status through Firebase.

## 📌 Project Overview

The Smart Switch Board is designed to automate home electrical appliances using an ESP32 microcontroller.

The system integrates Firebase for real-time communication, allowing users to control connected appliances remotely. It also includes a WiFi configuration system that allows users to connect the device to a WiFi router and change network credentials without modifying the firmware.

## ✨ Features

- **ESP32-Based Control:** Controls multiple electrical appliances using an ESP32.
- **Touch Switch Control:** Manual appliance control using touch sensors.
- **Firebase Integration:** Real-time communication between the ESP32 and Firebase.
- **WiFi Configuration:** Configure WiFi credentials through a web-based interface.
- **Access Point (AP) Mode:** ESP32 creates its own WiFi hotspot for initial configuration.
- **Station (STA) Mode:** Connects to an available WiFi router.
- **AP + STA Mode:** Keeps the configuration hotspot active while connected to the router.
- **WiFi Credential Storage:** Saves SSID and password in ESP32 Preferences (NVS).
- **Router Reconfiguration:** Change WiFi network credentials through the ESP32 configuration webpage.
- **Device Control Web Server:** Provides a local web interface for device control.
- **Current Monitoring:** Monitors electrical current using a current sensor.
- **Automatic WiFi Reconnection:** Supports reconnection when WiFi connectivity is interrupted.

## 🛠️ Hardware Requirements

| Component | Purpose |
|---|---|
| ESP32 Development Board | Main controller |
| Touch Sensors | Manual switch input |
| Relay Modules | Appliance switching |
| Current Sensor | Electrical current monitoring |
| Power Supply | ESP32 and circuit power |
| Connecting Wires | Hardware interfacing |

<img width="1536" height="1024" alt="Smart Touch Switch Board Concept" src="https://github.com/user-attachments/assets/b62f0205-c155-4b1f-8d65-e9e31501d655" />

*Note: Confirm the exact relay, touch sensor, current sensor and power supply models according to your hardware implementation.*

## 💻 Software Requirements

- Arduino IDE
- ESP32 Board Package
- C/C++ Programming
- Firebase
- WiFi Library
- WebServer Library
- Preferences Library

## 📚 Arduino Libraries

The project uses the following libraries:

- `WiFi.h`
- `WebServer.h`
- `Preferences.h`
- `WiFiClientSecure.h`
- Firebase library used in the firmware

Install the required libraries and configure the ESP32 board package before compiling.

## 📡 WiFi Configuration System

The project supports AP + STA WiFi operation.

### 1. Access Point Mode

When WiFi credentials are unavailable or the saved router cannot be reached, the ESP32 creates its own WiFi hotspot.

| Parameter | Value |
|---|---|
| WiFi SSID | ESP-Setup |
| Password | 12345678 |
| Default AP IP | 192.168.4.1 |

Connect your mobile phone or laptop to the ESP-Setup network.

Open the following address in a browser:

`http://192.168.4.1`

### 2. WiFi Network Selection

The configuration webpage scans available WiFi networks and displays them in a dropdown list.

1. Select the required WiFi network.
2. Enter the WiFi password.
3. Press Connect.
4. ESP32 saves the credentials in Preferences (NVS).
5. ESP32 connects to the selected router.

### 3. AP + STA Operation

After successful connection, both WiFi interfaces remain active.

- AP Mode: Used for WiFi configuration.
- STA Mode: Used for router connectivity and Firebase communication.

The configuration hotspot remains available, allowing users to change the router credentials whenever required.

### 4. IP Address Access

| Interface | Purpose |
|---|---|
| AP IP – 192.168.4.1 | WiFi configuration |
| STA IP – Router assigned IP | Device control webpage |

The STA IP address can be checked through the Arduino Serial Monitor.

<img width="1919" height="1079" alt="Screenshot 2026-12-12 054817" src="https://github.com/user-attachments/assets/1e8a8a1c-1f01-4d91-8621-c005848ef62e" />

## 🔥 Firebase Integration

Firebase is used for communication between the ESP32 and the home automation system.

Main functionalities include:

- Sending device status updates.
- Reading appliance control commands.
- Updating switch states.
- Synchronizing device information.
- Monitoring connected device data.

Firebase configuration credentials must be added before uploading the firmware.

## ⚙️ Project Working Principle

1. ESP32 initializes the connected hardware.
2. Reads previously saved WiFi credentials from Preferences.
3. Attempts to connect to the configured router.
4. Starts AP mode if WiFi connection fails.
5. Provides a web-based WiFi configuration page.
6. Saves new WiFi credentials when submitted.
7. Connects to the selected router.
8. Maintains AP + STA connectivity.
9. Communicates with Firebase.
10. Controls appliances through touch inputs and remote commands.
11. Monitors electrical current and updates device information.

## 📂 Project Structure

```text
Home-automation-smart-switch-board/
│
├── smartboard_Firebase_4_1/
│   │
│   ├── smartboard_Firebase_4_1.ino
│   ├── wifi_manager.h
│   ├── device_controle.h
│   │
│   └── README.md
│
└── README.md
```

*File names and folder structure should be adjusted to match the actual repository.*

## 🚀 Installation and Setup

### Step 1: Clone the Repository

```bash
git clone https://github.com/Pandarikuntun/Home-automation-smart-switch-boar.git
```

### Step 2: Open the Project

Open the `smartboard_Firebase_4_1` folder in Arduino IDE.

### Step 3: Configure Firebase

Add your Firebase project configuration and required authentication details to the firmware.

Do not upload private API keys, passwords, or authentication tokens to a public repository.

### Step 4: Select ESP32 Board

Select the appropriate ESP32 development board and COM port in Arduino IDE.

### Step 5: Upload Firmware

Compile and upload the firmware to the ESP32.

https://pandari2003.github.io/iot_modules_aurdino//smart_switch_board/samrt_dasboard.html

### Step 6: Configure WiFi

Connect to the ESP-Setup hotspot and open `http://192.168.4.1` to configure your router connection.

### Step 7: Start Home Automation

Once connected, access the device through its router-assigned IP address and use the configured Firebase communication.

## 🔒 Security Considerations

- Avoid publishing WiFi passwords.
- Never commit Firebase authentication tokens or private credentials.
- Use appropriate relay isolation and electrical protection.
- Restrict access to the configuration interface where necessary.
- Use secure authentication for remote device control.

## 🔮 Future Improvements

- Mobile application integration.
- Energy consumption monitoring.
- Appliance scheduling and automation.
- Improved WiFi configuration interface.
- Network failure recovery.
- Multiple-user access management.
- Enhanced device security.

## 👨‍💻 Author

**K. Pandari**

Embedded Systems Engineer | IoT Developer

**Project:** Home Automation Smart Switch Board

**Repository:** [Home Automation Smart Switch Board](https://github.com/Pandarikuntun/Home-automation-smart-switch-boar)

---

⭐ If you find this project useful, consider giving the repository a star! the cloud for energy-saving insights.
• [ ] Matter / HomeKit / Alexa Integration: Expose endpoints for native voice-assistant ecosystems.
• [ ] Custom PCB & BIS/CE Certification: Transition from modular dev-boards to a single-enclosure PCB ready for mass manufacturing.
