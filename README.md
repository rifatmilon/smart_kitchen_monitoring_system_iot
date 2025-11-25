# Smart Kitchen Monitoring System – ESP32 IoT Automation

A fully offline smart kitchen automation system based on the **ESP32**, designed to monitor critical environmental conditions and trigger safety automations in real time.  
The system operates as a **standalone Wi-Fi Access Point**, hosting a responsive dashboard that visualizes live sensor data without requiring an external router or internet connection.

## 1. Overview

This system brings together environmental sensing, safety monitoring, and automated device control into a single ESP32-powered solution. It continuously measures:

- Temperature & humidity  
- Gas concentration via MQ2 (analog) sensor  
- Motion via PIR sensor  

Based on sensor inputs, it autonomously controls:

- Exhaust fan  
- Kitchen lighting  
- Gas leak alarm (buzzer)  

The ESP32 serves a **real-time web dashboard** where users can monitor sensor readings, system states, and diagnostic information.

## 2. Features

### Real-Time Web Dashboard
- Accessible via:  
  `http://192.168.4.1`  
- Auto-refresh every 5 seconds  
- Displays temperature, humidity, gas levels, motion detection  
- Shows system status, free memory, connected clients, uptime  
- Hosted entirely on ESP32 in AP mode

### Automation & Safety
- Temperature-based exhaust control  
- Motion-activated lighting  
- Gas leak alarm with buzzer  
- Fully autonomous logic running on-device  

### Wi-Fi Access Point (ESP32 hosted)
- **SSID:** `Smart_Kitchen_AP`  
- **Password:** `12345678`  
- No internet required  

## 3. System Architecture

The architecture diagram is included in the repository:

![System Architecture](system_architecture/system_architecture.png)

This diagram illustrates:

- Sensor → ESP32 data flow  
- Automation logic path  
- Web dashboard communication loop  
- Relay/buzzer actuation pipeline  

## 4. Hardware Setup

### Microcontroller
- **ESP32** (Wi-Fi AP, web server, automation logic)

### Sensors
- **DHT11:** temperature & humidity  
- **MQ2:** gas concentration (analog)  
- **PIR sensor:** motion detection  

### Actuators
- **Relay 1:** exhaust fan control  
- **Relay 2:** kitchen light control  
- **Buzzer:** gas alarm indication  

### Power
- 5V external supply or USB power to ESP32  

### Notes
- MQ2 sensor requires ~30 seconds warm-up for stable readings  

## 5. System Behavior

### Temperature Control
- When temperature exceeds threshold, the exhaust fan turns **ON**  
- Turns **OFF** automatically once safe levels are reached  

### Motion-Based Lighting
- Motion detected → kitchen light **ON**  
- No motion → light **OFF**  

### Gas Leak Protection
- Gas level above threshold triggers:
  - Alarm state  
  - Audible buzzer  
  - Dashboard alert  

### Status Reporting
The system continuously updates:
- Sensor readings  
- System state
- Uptime  
- Memory availability  
- Number of active clients  
- Total dashboard requests  

## 6. API Documentation

### Diagnostics Endpoint
```
/diagnostics
```

### Method
```
GET
```

### Returns
A structured JSON object containing:

- Temperature  
- Humidity  
- Gas ADC + voltage  
- Motion state  
- Alarm state  
- Connected clients  
- Total requests  
- Free heap memory  
- Uptime  
- Server IP  

Useful for external tools, mobile apps, or integration with home automation systems.

## 7. Usage

1. Power up the ESP32 
2. Install required Libraries (Listed in requirements.txt)
3. Select `ESP32 dev module` from the Board Manager and correct port.
4. Upload the firmware (smart_kitchen_system.ino)
5. Connect to Wi-Fi:
   - **SSID:** `Smart_Kitchen_AP`  
   - **Password:** `12345678`  
6. Open the dashboard in a browser:  
   ```
   http://192.168.4.1
   ```
7. Monitor all live values and automated system states  

## 7. Dashboard Screenshots

### 7.1 Connection Successful (Client Connected)
![Smart Kitchen Dashboard – Connection Successful](dashboard_screenshots/connection_success.png)

### 7.2 Gas Alarm Active
![Smart Kitchen Dashboard – Gas Alarm State](dashboard_screenshots/gas_alarm.png)

### 7.3 Motion Detected – Auto Light Control
![Smart Kitchen Dashboard – Motion Detected](dashboard_screenshots/motion_detected.png)

## 8. Future Enhancements

- MQTT / cloud dashboard support  
- Home Assistant integration  
- Historical data logging (SPIFFS / SD card)  
- Push notifications for gas alarms  
- Flame sensor integration  
- PWA-based mobile interface  
- Energy monitoring for appliances  

## 9. Author

**Md. Rifat Aknda**  
AI/ML Engineer • IoT Developer  
Focused on IoT automation, ML, and AI-driven systems.

GitHub: [rifatmilon](https://github.com/rifatmilon)  
LinkedIn: [Md. Rifat Aknda](https://www.linkedin.com/in/rifatmilon/)

