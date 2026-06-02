# Smart Weather Station and Alarm System (ESP32)

## Overview

This project presents a smart weather station and alarm system built using the ESP32 microcontroller. The device combines environmental monitoring, alarm management, and automatic night lighting in a single embedded system.

The system displays current date and time, measures indoor and outdoor temperature, monitors air humidity, allows users to configure an alarm clock, and automatically activates lighting during nighttime when motion is detected.

Time can be synchronized automatically using an NTP server over WiFi or configured manually through the built-in settings menu.

---

## Features

* Real-time clock with date display
* Automatic time synchronization using NTP
* Manual date and time configuration
* Outdoor temperature measurement (DHT11)
* Outdoor humidity measurement (DHT11)
* Indoor temperature measurement (DS18B20)
* Configurable alarm clock
* Audible alarm using a buzzer
* Automatic alarm deactivation after 30 seconds
* OLED graphical user interface
* Multi-page display system
* Motion-activated night light
* Configurable night mode operating hours
* Button debouncing for reliable user input
* WiFi connectivity

---

## Hardware Components

### Main Controller

* ESP32 Development Board

### Sensors

* DHT11 Temperature and Humidity Sensor
* DS18B20 Digital Temperature Sensor
* PIR Motion Sensor

### Output Devices

* SSD1306 OLED Display (128x64)
* Active Buzzer
* LED

### User Controls

* SET Button
* INCREASE Button
* DECREASE Button
* PAGE Button

---

## Software and Libraries

The project was developed using Arduino IDE and the following libraries:

```cpp
WiFi.h
Wire.h
Adafruit_GFX.h
Adafruit_SSD1306.h
DHT.h
OneWire.h
DallasTemperature.h
TimeLib.h
```

---

## System Architecture

The application consists of several functional modules:

* Time synchronization and clock management
* OLED user interface
* Alarm configuration and handling
* Temperature and humidity monitoring
* Motion detection and night light control
* User input processing
* WiFi communication

---

## User Interface

The OLED display provides two main screens.

### Clock Screen

Displays:

* Current time
* Current date
* Alarm time
* Alarm status (ON/OFF)

### Sensor Screen

Displays:

* Outdoor temperature
* Outdoor humidity
* Indoor temperature

Users can switch between screens using the PAGE button.

---

## Alarm System

The alarm functionality allows the user to:

* Set alarm hours
* Set alarm minutes
* Enable or disable the alarm

When the configured alarm time is reached:

* The buzzer is activated
* The alarm sounds for 30 seconds
* The user may manually deactivate it using the SET button

---

## Night Light Mode

The system includes an automatic night lighting feature.

The LED is activated when:

1. Motion is detected by the PIR sensor
2. Current time falls within the configured night period

The LED remains active for a predefined duration and then turns off automatically.

Default night schedule:

* Start: 22:00
* End: 06:00

---

## Operating Modes

### Automatic Mode

The ESP32 connects to WiFi and synchronizes time using an NTP server.

### Manual Mode

The user can manually configure:

* Day
* Month
* Year
* Hour
* Minute

This mode allows operation without internet access.

---

## Screenshots

### Circuit Design (Wokwi)

This simulation presents the complete circuit design used during development, including the ESP32, sensors, OLED display, buttons, buzzer, PIR sensor, and LED connections.

<img width="978" height="749" alt="wokwi_circuit" src="https://github.com/user-attachments/assets/e1d0f976-16fb-4c76-ba7e-377ab2d4afeb" />


---

### Physical Hardware Setup

Physical implementation of the system using the ESP32 microcontroller and connected peripherals.

<img width="768" height="574" alt="Zrzut ekranu 2026-06-02 180934" src="https://github.com/user-attachments/assets/b8b62624-ac21-4b5d-a1a3-848504861f66" />


---

### Night Mode and Clock Screen

Demonstration of the automatic night lighting feature activated by motion detection during configured nighttime hours.

<img width="1087" height="813" alt="night_mode jpg" src="https://github.com/user-attachments/assets/4ff0d82c-e1c9-475e-87f6-05c235fe0fdd" />


---

### Sensor Data Screen

Interface presenting temperature and humidity measurements collected from the DHT11 and DS18B20 sensors.

<img width="972" height="727" alt="Zrzut ekranu 2026-06-02 180812" src="https://github.com/user-attachments/assets/adaa9bb1-efc7-48cc-b388-cc0edf41fee2" />



## Testing

The system was tested both in simulation and on real hardware.

### Verified Functionalities

* OLED display operation
* WiFi connectivity
* NTP synchronization
* Alarm triggering and deactivation
* Button handling and navigation
* PIR motion detection
* Automatic LED control
* DHT11 sensor readings
* DS18B20 sensor readings
* Manual configuration mode

Testing confirmed stable and correct operation of all implemented features.

---

## Challenges and Solutions

DS18B20 incorrect readings → fixed with initialization and validation  
Button bounce issues → fixed with debouncing  
Time sync delay → fixed with forced sync after WiFi connection  

---

## Possible Applications

* Smart weather station
* Digital alarm clock
* Home environmental monitoring
* Smart night lighting
* Educational IoT project
* ESP32 learning platform

---

## Project Structure

```text
.
├── README.md
└── main.ino
```
Single-file ESP32 project containing full system implementation.
