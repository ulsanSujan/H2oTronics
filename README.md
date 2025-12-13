H2oTronics

# 🚰 Smart Water Pump Automation System

### **Arduino UNO R4 WiFi + MQTT + Node-RED (GitHub Developer Pack Hosted)**

This project is a fully automated **IoT water pump system** using Arduino UNO R4 WiFi, MQTT, and Node-RED, now **hosted online 24/7** using GitHub Student Developer Pack cloud credits.

---

## 🌟 Key Features

* 🌐 **WiFi-enabled Arduino UNO R4**
* 📡 **MQTT Publish/Subscribe** communication
* 💧 **Water level monitoring via ultrasonic sensor**
* 🛑 **Dry-run pump protection**
* 🔌 **Automatic shutdown on WiFi/MQTT disconnect**
* 🖥️ **Node-RED dashboard hosted on cloud VPS**
* 📱 Remote access via web/mobile

---

## 🧩 Hardware Components & Wiring

| Component                  | Arduino Pin / Connection                          | Purpose                   |
| -------------------------- | ------------------------------------------------- | ------------------------- |
| Arduino UNO R4 WiFi        | USB or external power                             | Main controller           |
| HC-SR04 Ultrasonic Sensor  | TRIG → D10, ECHO → D9                             | Measures water level      |
| 1-Channel Relay Module     | IN → D7, VCC → 5V, GND → GND                      | Switches mini pump ON/OFF |
| Mini Water Pump            | Connected via relay COM/NO, powered by 9V battery | Water pumping             |
| 9V Battery                 | Connected to pump only                            | External power source     |
| I2C LCD Display (optional) | SDA → A4, SCL → A5, VCC → 5V, GND → GND           | Local water-level display |
| Breadboard & Jump Wires    | N/A                                               | Circuit assembly          |

**Wiring Notes:**

* Ensure the relay **GND is common** with Arduino GND.
* The **pump is powered separately**; relay acts as a switch.
* LCD display is optional; system works without it.
* Ultrasonic sensor should be **facing the water surface** without obstruction.

---

## 🔧 Software & System Logic

### Arduino UNO R4 Logic

1. Connect to WiFi.
2. Publish water level, pump status, and system status via MQTT.
3. Receive **ON/OFF commands** from Node-RED dashboard.
4. Pump operates **only if sensor confirms safe water level**.
5. Auto-shutdown if WiFi or MQTT disconnects.

 <img width="500" height="300" alt="iot system image" src="https://github.com/user-attachments/assets/6de80205-4979-425e-a238-cba76066a2b0" />


### System Bug Fixes Implemented

| Issue                                      | Solution                                                       |
| ------------------------------------------ | -------------------------------------------------------------- |
| Sensor readings jump due to water splashes | Average **5 consecutive readings** before sending updates      |
| Pump may run with empty tank               | Pump **requires safe water level**; app cannot override sensor |
| Pump may continue during network drop      | Automatic **shutdown on WiFi/MQTT disconnect**                 |

---

## 🔧 Node-RED Dashboard (Hosted via VPS)

* Real-time tank level gauge
* Pump ON/OFF button
* Master switch status
* MQTT logs & system health

**Topics:**

```
watersystem/r4/control  → Cloud → Arduino (ON/OFF)
watersystem/r4/level    → Arduino → Cloud (%)
watersystem/r4/pump     → Arduino → Cloud (ON/OFF)
watersystem/r4/master   → Arduino → Cloud (System health)
```

---

<img width="500" height="350" alt="image" src="https://github.com/user-attachments/assets/7499fc6d-a8ff-4278-95a3-e87a92838bb4" /># 

Project Hosting and Deployment Report
This report outlines the strategy for deploying the project environment, including the MQTT Broker and Node-RED dashboard, on a Virtual Private Server (VPS) provisioned using the GitHub Student Developer Pack.

I. Cloud Environment Provisioning
The cloud resource was claimed and configured using the GitHub Developer Pack credits.

Claim Cloud Credits: Navigate to the GitHub Student Developer Pack website.

Select Provider: Select the preferred cloud provider (e.g., DigitalOcean or Microsoft Azure) and follow the instructions to apply credits and create the account.

II. DigitalOcean Droplet Setup
A VPS (Droplet) was created to host the system applications.

Droplet Creation: Log into the cloud provider dashboard and create a new Droplet.

Configuration: Choose Ubuntu LTS (22.04 recommended) as the operating system and select an SSH Key or Password for authentication.

Naming: Name the Droplet (e.g., nodered-iot-host) and finalize the creation.

III. System Installation and Broker Setup
This phase involves connecting to the Droplet and installing the core software: Mosquitto MQTT Broker and Node-RED.

Connect via SSH: Establish a secure connection to the Droplet.

Bash

ssh your_user@your_droplet_ip_address
System Update: Update the local package index.

Bash

sudo apt update
Install MQTT Broker: Install the Mosquitto broker and client tools.

Bash

sudo apt install mosquitto mosquitto-clients -y
Install Node-RED & Dependencies: Run the script to install Node.js, npm, and Node-RED.

Bash

bash <(curl -sL https://raw.githubusercontent.com/node-red/linux-installers/master/deb/update-nodejs-and-nodered)
Enable and Start Node-RED: Configure Node-RED to start automatically on boot and start the service immediately.

Bash

sudo systemctl enable nodered
sudo systemctl start nodered
IV. Node-RED Security and Access Configuration
The Node-RED dashboard was secured with password authentication, and the server's firewall was configured.

Generate Password Hash: Use the Node-RED administrative utility to generate a secure desired pw.

Node-RED Password Hashing Procedure
Step 1: Navigate to the Node-RED Directory
Before running the installation command, ensure your terminal is in the Node-RED user directory (~/.node-red).

Bash

cd ~/.node-red
Step 2: Install the bcryptjs Module
The bcryptjs module is required to generate the secure password hash. Run the following command inside the Node-RED directory.

Bash

npm install bcryptjs
Step 3: Generate the Password Hash
Execute the following JavaScript command using Node.js.

Bash

node -e 'console.log(require("bcryptjs").hashSync("MySecureDashboardPassword123", 8))'

Bash

nano ~/.node-red/settings.js
Implement Security: Insert the following code block into the configuration file, replacing the placeholders with the chosen username and the generated hash string.

JavaScript

adminAuth: {
    type: "credentials",
    users: [
        {
            username: "<_username>",
            hash: "<the_generated_hash_string>",
            permissions: "*"
        }
    ]
},
Node-RED Restart: Restart the Node-RED service to load the new security configuration.

Bash

sudo systemctl restart nodered
Firewall Configuration: Open the firewall ports for Node-RED (1880) and MQTT (1883).

Bash

sudo ufw allow 1880/tcp
sudo ufw allow 1883/tcp
sudo ufw enable
V. Flow Development and Version Control
The final steps involve deploying and managing the application logic.

Access Node-RED Editor: Access the editor via a web browser using the droplet's IP address. http://your_droplet_ip_address:1880

Configure MQTT Input: Add an MQTT Input Node and configure the broker settings (e.g., Host: localhost, Port: 1883). Set the topics to match the data being published by the Arduino or IoT device.

Build Flows: Create flows for dashboard controls, data processing, and status display.

## 🔋 Power Setup

* Arduino: USB or 5V adapter
* Pump: 9V battery (via relay)
* Relay **isolates Arduino from high load**

---
---

## 🧪 Testing Checklist

* WiFi connection verified
* MQTT broker connects via HiveMQ Cloud
* Node-RED dashboard loads on VPS
* Pump auto-shutdown works
* Dashboard reflects real-time status

---

## 🚀 Future Improvements

* Push notifications
* Mobile app integration (Blynk / Arduino IoT Cloud)
* Multi-tank support
* Waterproof ultrasonic sensor housing

---

## 📜 License

MIT License

---

👤 Author

ht0Tronics
Smart Water Pump Automation System — **GitHub Hosted**
2025

---

