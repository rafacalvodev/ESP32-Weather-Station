#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ESP_Mail_Client.h>

// --- Configuración de hardware ---
#define DHTPIN 4
#define DHTTYPE DHT11

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C // Cambiar a 0x3D si tu módulo usa esa dirección I2C

// --- Credenciales WiFi y ThingSpeak ---
const char* ssid = "TU_RED_WIFI";
const char* password = "TU_CONTRASEÑA_WIFI";
const char* writeApiKey = "TU_WRITE_API_KEY";
const char* serverUrl = "http://api.thingspeak.com/update";

// --- Configuración SMTP (Gmail) ---
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465

// Credenciales de correo
#define AUTHOR_EMAIL "rafael.calvo.gonzalez@gmail.com"         // Correo desde el que se envía
#define AUTHOR_PASSWORD "eqzv galj dvhq sqxo"      // Contraseña de aplicación de 16 caracteres
#define RECIPIENT_EMAIL "rafael.calvo.gonzalez@gmail.com" // Correo que recibirá el aviso


// --- Intervalos no bloqueantes (ms) ---
const unsigned long displayIntervalMs = 2000;   // Refresco de OLED y lectura local
const unsigned long sendIntervalMs = 60000;     // 1 minuto para ThingSpeak
const unsigned long emailIntervalMs = 3600000;  // 1 hora para correo

unsigned long lastDisplayTime = 0;
unsigned long lastSendTime = 0;
unsigned long lastEmailTime = 0;

float currentTemp = NAN;
float currentHum = NAN;
String systemStatus = "Iniciando...";

DHT dht(DHTPIN, DHTTYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
SMTPSession smtp;

void actualizarOLED(float temperatura, float humedad, const String& estado) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.println("Estacion Clima ESP32");
  display.drawLine(0, 10, SCREEN_WIDTH - 1, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  if (isnan(temperatura) || isnan(humedad)) {
    display.println("Temp: --.- C");
    display.println("Hum:  --.- %");
  } else {
    display.print("Temp: ");
    display.print(temperatura, 1);
    display.println(" C");

    display.print("Hum:  ");
    display.print(humedad, 1);
    display.println(" %");
  }

  display.drawLine(0, 40, SCREEN_WIDTH - 1, 40, SSD1306_WHITE);
  display.setCursor(0, 46);
  display.print("Estado: ");
  display.println(estado);

  display.display();
}

void enviarThingSpeak(float temperatura, float humedad) {
  if (WiFi.status() != WL_CONNECTED) {
    systemStatus = "Sin WiFi";
    Serial.println("WiFi desconectado, reintentando...");
    WiFi.reconnect();
    return;
  }

  HTTPClient http;
  String url = String(serverUrl) + "?api_key=" + writeApiKey +
               "&field1=" + String(temperatura, 1) +
               "&field2=" + String(humedad, 1);

  http.begin(url);
  int httpCode = http.GET();

  if (httpCode > 0) {
    String response = http.getString();
    systemStatus = "TS OK (" + response + ")";
    Serial.println("ThingSpeak HTTP code: " + String(httpCode) + " | Entry ID: " + response);
  } else {
    systemStatus = "Error TS";
    Serial.println("Error en la petición HTTP: " + http.errorToString(httpCode));
  }
  http.end();
}

void enviarCorreo(float temperatura, float humedad) {
  systemStatus = "Enviando mail...";
  actualizarOLED(temperatura, humedad, systemStatus);
  Serial.println("Preparando envío de correo...");

  Session_Config config;
  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;
  config.login.email = AUTHOR_EMAIL;
  config.login.password = AUTHOR_PASSWORD;
  config.login.user_domain = "";

  SMTP_Message message;
  message.sender.name = "Estación Clima ESP32";
  message.sender.email = AUTHOR_EMAIL;
  message.subject = "Reporte Horario - Estación de Clima";
  message.addRecipient("Usuario", RECIPIENT_EMAIL);

  String texto = "Hola,\n\n";
  texto += "Aquí tienes el reporte climático actual de tu estación ESP32:\n";
  texto += "- Temperatura: " + String(temperatura, 1) + " °C\n";
  texto += "- Humedad relativa: " + String(humedad, 1) + " %\n\n";
  texto += "Datos registrados en ThingSpeak.";

  message.text.content = texto.c_str();
  message.text.charSet = "utf-8";
  message.text.transfer_encoding = Content_Transfer_Encoding::enc_7bit;

  if (!smtp.connect(&config)) {
    systemStatus = "Error SMTP";
    Serial.println("Error al conectar al servidor SMTP: " + smtp.errorReason());
    return;
  }

  if (!MailClient.sendMail(&smtp, &message)) {
    systemStatus = "Error Mail";
    Serial.println("Error al enviar correo: " + smtp.errorReason());
  } else {
    systemStatus = "Mail enviado";
    Serial.println("Correo enviado exitosamente.");
  }

  smtp.closeSession();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = GPIO 21, SCL = GPIO 22

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("Error al iniciar la pantalla OLED");
    while (true) {}
  }

  actualizarOLED(NAN, NAN, "WiFi...");
  dht.begin();

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  systemStatus = "WiFi OK";
  Serial.println("\nWiFi conectado. IP: " + WiFi.localIP().toString());
  actualizarOLED(NAN, NAN, systemStatus);

  MailClient.networkReconnect(true);
}

void loop() {
  unsigned long currentMillis = millis();

  // --- TAREA 1: Lectura local y refresco OLED ---
  if (currentMillis - lastDisplayTime >= displayIntervalMs) {
    lastDisplayTime = currentMillis;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      systemStatus = "Error DHT11";
      Serial.println("No se puede detectar el sensor");
    } else {
      currentHum = h;
      currentTemp = t;
      if (WiFi.status() == WL_CONNECTED && systemStatus == "Sin WiFi") {
        systemStatus = "WiFi OK";
      }
      Serial.print("Temperatura: ");
      Serial.print(currentTemp);
      Serial.print(" °C  Humedad: ");
      Serial.print(currentHum);
      Serial.println(" %");
    }

    actualizarOLED(currentTemp, currentHum, systemStatus);
  }

  // --- TAREA 2: Envío a ThingSpeak cada 1 minuto ---
  if (currentMillis - lastSendTime >= sendIntervalMs) {
    lastSendTime = currentMillis;
    if (!isnan(currentTemp) && !isnan(currentHum)) {
      enviarThingSpeak(currentTemp, currentHum);
      actualizarOLED(currentTemp, currentHum, systemStatus);
    }
  }

  // --- TAREA 3: Envío de correo cada 1 hora ---
  if (currentMillis - lastEmailTime >= emailIntervalMs) {
    if (!isnan(currentTemp) && !isnan(currentHum) && WiFi.status() == WL_CONNECTED) {
      lastEmailTime = currentMillis;
      enviarCorreo(currentTemp, currentHum);
      actualizarOLED(currentTemp, currentHum, systemStatus);
    }
  }
}
