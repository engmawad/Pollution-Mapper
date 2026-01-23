🌆 Smart Street Environmental Monitoring Robot

📌 Project Overview

In polluted and potentially hazardous street environments, human safety can be at risk, making smart technology an essential solution.

This robot is designed to navigate streets and urban areas to monitor environmental conditions and collect critical data such as:

- 🌡️ Temperature
- 💧 Humidity
- 🧪 Air Quality (Gas Levels)
- 🔊 Sound Intensity

The primary goal of this project is to minimize direct human exposure to environmental hazards by performing real-time environmental monitoring in streets that may pose health or safety risks.

---

📱 Robot Control System (Android Application)

The robot is controlled using an Android application connected via Bluetooth, allowing:

- Smooth and precise movement in all directions
- Real-time display of sensor data:
   - Temperature
   - Humidity
   - Air quality
   - Sound level

---

🗺️ GPS Tracking System

The robot is equipped with a GPS module (NEO-6M) that continuously tracks its location.

🧭 Features:

- The Android application displays the robot’s position on an interactive map
- Users can:
   - Monitor robot movement in real-time
   - Identify polluted or hazardous street areas accurately

---

💾 Data Logging & History

In addition to real-time monitoring:

- The application stores historical sensor readings
- Users can:
   - Review past data
   - Analyze environmental conditions over time
   - Compare pollution levels across different locations

---

🧠 How the System Works

1. The robot moves through streets using 4 DC motors.
2. Sensors continuously collect environmental data.
3. GPS tracks the robot’s position.
4. Data is sent to the Android app via Bluetooth.
5. The application:
   - Displays data in real-time
   - Shows robot position on the map
   - Stores data for later analysis

---

🧰 Components List

Component| Description
ESP32| Main microcontroller
Motor Driver| Two L298N
DC Motors| Four 6V DC motors
Bluetooth Module| HC-05
Robot Body| 3D Printed Chassis
Batteries| Two 3.7V batteries
Battery Holder| For batteries
Voltage Regulator| 7805
GPS Module| NEO-6M
Sound Sensor| Sound intensity detection
DHT11 Sensor| Temperature & humidity
MQ-135 Sensor| Air quality / gas detection

---

📊 Sensors Used

- 🌡️ DHT11 → Temperature & Humidity
- 🧪 MQ-135 → Air quality
- 🔊 Sound Sensor → Noise level
- 🗺️ GPS (NEO-6M) → Location tracking

---

🎯 Applications

- Smart city monitoring
- Pollution detection in streets
- Environmental data collection
- Health and safety monitoring
- Urban research projects


📄 License

(Optional) Add license info here)
