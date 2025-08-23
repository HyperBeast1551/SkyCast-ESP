# Sky Cast ESP ☁️🌡️

Sky Cast ESP is a Wi-Fi enabled **IoT Weather Station** built using the **ESP8266 (NodeMCU)**.  
It reads **Temperature & Humidity (DHT11 Sensor)** and displays the values on both a **16x2 I2C LCD** and a **web-based dashboard** hosted directly on the ESP module.

---

## ✨ Features
- 📡 **Real-time Weather Monitoring** using DHT11  
- 💻 **Web Dashboard** with a clean professional interface  
- 📺 **16x2 I2C LCD** for instant local readings  
- 🌐 Hosted directly on ESP8266 (no external server required)  
- 🔄 Automatic updates every few seconds  

---

## 🛠️ Components Used
- ESP8266 NodeMCU (ESP-12E)  
- DHT11 Temperature & Humidity Sensor  
- 16x2 LCD with I2C Module (PCF8574 at address `0x27`)  
- Jumper wires  
- Breadboard 

---

## 🔌 Pin Connections

### LCD (I2C – PCF8574, Address: `0x27`)
| LCD Pin | I2C Module | ESP8266 Pin |
|---------|------------|--------------|
| SDA     | SDA        | **D2 (GPIO4)** |
| SCL     | SCL        | **D1 (GPIO5)** |
| VCC     | VCC        | 3.3V |
| GND     | GND        | GND |

### DHT11 Sensor
| DHT11 Pin | ESP8266 Pin |
|-----------|-------------|
| VCC       | 3.3V |
| GND       | GND |
| DATA      | **D4 (GPIO2)** |


---

## 🔧 Installation & Setup
1. Open the project in **Arduino IDE**  
2. Install the required libraries:  
   - `ESP8266WiFi`  
   - `ESP8266WebServer`  
   - `Adafruit Unified Sensor`  
   - `DHT sensor library`  
   - `LiquidCrystal_I2C`  
3. Update your **Wi-Fi SSID & Password** in the code  
4. Connect the hardware as shown in the wiring section  
5. Upload the sketch to the ESP8266  

---

## 🌐 Web Dashboard Preview
- Once uploaded, open the **Serial Monitor** to find the ESP8266 IP address  
- Enter the IP in your browser to access the dashboard  
- View **temperature & humidity** in a clean, auto-refreshing UI  

---

## 📸 LCD Preview
- Displays **Temperature (°C)** and **Humidity (%)**  
- Updates in real-time  

---

## 📄 License
This project is licensed under the **MIT License** – see the [LICENSE](LICENSE) file for details.  
