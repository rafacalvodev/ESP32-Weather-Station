# ESP32 Weather Station / Estación Meteorológica con ESP32

[English](#english) | [Español](#español)

## 🇬🇧 English

### Overview

A physical IoT weather station built with an **ESP32**, a **DHT11** temperature and humidity sensor, and a **0.98-inch I2C OLED display** (`SSD1306`, 128×64) mounted on two 400-point breadboards put together and programmed via the **Arduino IDE**.

Using a local Wi-Fi connection and non-blocking `millis()` scheduling, the system performs three concurrent tasks:

1. **Local Display:** Updates temperature (°C), relative humidity (%), and system status on the OLED screen every 2 seconds.
2. **Cloud Telemetry (ThingSpeak):** Sends temperature (`field1`) and humidity (`field2`) via HTTP GET every 1 minute to plot real-time graphs.
3. **Email Reports (SMTP):** Sends hourly climate summaries via Gmail SMTP (`ESP_Mail_Client`) on port `465`.

📊 **Live ThingSpeak Channel & Graphs:** <https://thingspeak.mathworks.com/channels/3595611/>

### Hardware & Pinout

| Component | ESP32 Pin / Interface | Notes |
| :--- | :--- | :--- |
| **DHT11 Sensor** | `GPIO 4` | Reads temperature and humidity (`DHT.h`) |
| **OLED Display (0.98")** | `GPIO 21` (SDA), `GPIO 22` (SCL) | I2C address `0x3C` (`Adafruit_SSD1306`) |
| **Power & Board** | 2x400-point Breadboards + USB | Wi-Fi STA mode, Serial at `115200` baud |


---

## 🇪🇸 Español

### Descripción General

Estación meteorológica física IoT desarrollada con un microcontrolador **ESP32**, un sensor de temperatura y humedad **DHT11** y una **pantalla OLED I2C de 0.98 pulgadas** (`SSD1306`, 128×64), montada sobre dos protobards de 400 puntos pegadas y programada en **Arduino IDE**.

Mediante conexión WiFi local y temporización no bloqueante con `millis()`, el sistema ejecuta tres tareas simultáneas:

1. **Visualización local:** Actualiza cada 2 segundos la temperatura (°C), humedad relativa (%) y el estado del sistema en la pantalla OLED.
2. **Telemetría en la nube (ThingSpeak):** Envía temperatura (`field1`) y humedad (`field2`) por HTTP GET cada 1 minuto para graficar ambas variables por separado.
3. **Reportes por correo (SMTP):** Envía actualizaciones climáticas cada 1 hora mediante SMTP de Gmail (`ESP_Mail_Client`) en el puerto `465`.

📊 **Canal y Gráficas en Vivo (ThingSpeak):** <https://thingspeak.mathworks.com/channels/3595611/>

### Hardware y Conexiones (Pinout)

| Componente | Pin / Interfaz ESP32 | Notas |
| :--- | :--- | :--- |
| **Sensor DHT11** | `GPIO 4` | Lectura de temperatura y humedad (`DHT.h`) |
| **Pantalla OLED (0.98")** | `GPIO 21` (SDA), `GPIO 22` (SCL) | Dirección I2C `0x3C` (`Adafruit_SSD1306`) |
| **Alimentación y Montaje** | 2 Protoboards 400 puntos + USB | Modo WiFi STA, Monitor Serial a `115200` baudios |
