// Install the libraries 'ESP32Wifi' (included with the board) for the Wifi, 'U8g2' by Oliver for the screen,
// 'DHT sensor library' by Adafruit for the temp sensor and 'NTPClient' by Fabrice Weinberg

#include <WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

WiFiUDP ntpUDP;

NTPClient timeClient(ntpUDP, "europe.pool.ntp.org");

const char* ssid = "wifi-ssid";
const char* host = "host.example";
const int httpPort = 8086;

// InfluxDB
const String bucket = "bucket";
const String org = "org";
const String office = "building/office";
const String token = "<token>";

#include "DHT.h"

#include <U8g2lib.h>
#define OLED_RESET U8X8_PIN_NONE  // Reset pin
#define OLED_SDA 5
#define OLED_SCL 6
#define LED_BUILTIN 8

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, OLED_RESET, OLED_SCL, OLED_SDA);
int width = 72;
int height = 40;
int xOffset = 30;
int yOffset = 24;

#define DHT_PIN 0 // The esp32-c3-mini pin connected to DHT22 sensor
#define DHT_TYPE DHT22

DHT dht22(DHT_PIN, DHT_TYPE);

unsigned long tempCount = 0;
float tempSum = 0;
float tempMax = 0;
float tempMin = 100;
unsigned long humiCount = 0;
float humiSum = 0;
float humiMax = 0;
float humiMin = 100;
unsigned long seconds = 0;

void setup() {
  Serial.begin(9600);
  dht22.begin();
  u8g2.begin();
  u8g2.setContrast(255);     // set contrast to maximum
  u8g2.setBusClock(400000);  //400kHz I2C
  u8g2.setFont(u8g2_font_4x6_tr);
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.println();
  Serial.print("[WiFi] Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid);

  int tryDelay = 500;
  int numberOfTries = 20;

  // Wait for the WiFi event
  while (true) {

    switch (WiFi.status()) {
      case WL_NO_SSID_AVAIL: Serial.println("[WiFi] SSID not found"); break;
      case WL_CONNECT_FAILED:
        Serial.print("[WiFi] Failed - WiFi not connected! Reason: ");
        return;
        break;
      case WL_CONNECTION_LOST: Serial.println("[WiFi] Connection was lost"); break;
      case WL_SCAN_COMPLETED:  Serial.println("[WiFi] Scan is completed"); break;
      case WL_DISCONNECTED:    Serial.println("[WiFi] WiFi is disconnected"); break;
      case WL_CONNECTED:
        Serial.println("[WiFi] WiFi is connected!");
        Serial.print("[WiFi] IP address: ");
        Serial.println(WiFi.localIP());
        return;
        break;
      default:
        Serial.print("[WiFi] WiFi Status: ");
        Serial.println(WiFi.status());
        break;
    }
    delay(tryDelay);

    if (numberOfTries <= 0) {
      Serial.print("[WiFi] Failed to connect to WiFi!");
      // Use disconnect function to force stop trying to connect
      WiFi.disconnect();
      return;
    } else {
      numberOfTries--;
    }
  }

  timeClient.begin();
}

void readResponse(NetworkClient *client) {
  unsigned long timeout = millis();
  while (client->available() == 0) {
    if (millis() - timeout > 5000) {
      Serial.println(">>> Client Timeout !");
      client->stop();
      return;
    }
  }

  // Read all the lines of the reply from server and print them to Serial
  while (client->available()) {
    String line = client->readStringUntil('\r');
    Serial.print(line);
  }

  Serial.printf("\nClosing connection\n\n");
}

void handleOled(float temp, float humi, float tempAvg, float humiAvg, float tempMax, float tempMin, float humiMax, float humiMin, int hours, int minutes, int seconds){
  u8g2.clearBuffer();

  char buffer[20];
  snprintf(buffer, sizeof(buffer), "%.1fC %.1f%%", temp, humi);
  u8g2.drawStr(xOffset + 0, yOffset + 0, buffer);

  snprintf(buffer, sizeof(buffer), "avg %.1fC %.1f%%", tempAvg, humiAvg);
  u8g2.drawStr(xOffset + 0, yOffset + 10, buffer);

  snprintf(buffer, sizeof(buffer), "Max %.1fC %.1f%%", tempMax, humiMax);
  u8g2.drawStr(xOffset + 0, yOffset + 20, buffer);

  snprintf(buffer, sizeof(buffer), "Min %.1fC %.1f%%", tempMin, humiMin);
  u8g2.drawStr(xOffset + 0, yOffset + 30, buffer);

  snprintf(buffer, sizeof(buffer), "%ih %im %is", hours, minutes, seconds);
  u8g2.drawStr(xOffset + 0, yOffset + 40, buffer);

  u8g2.sendBuffer();
}

void loop() {
  timeClient.update();
  tempCount++;
  humiCount++;

  // wait a few seconds between measurements.
  delay(2000);
  seconds += 2;

  // read humidity
  float humi  = dht22.readHumidity();
  // read temperature as Celsius
  float temperature_C = dht22.readTemperature();
  // read temperature as Fahrenheit
  float temperature_F = dht22.readTemperature(true);

  // check if any reads failed
  if (isnan(humi) || isnan(temperature_C) || isnan(temperature_F)) {
    Serial.println("Failed to read from DHT sensor!");
  } else {
    char buffer[20];
    snprintf(buffer, sizeof(buffer), "humi=%.1f,temp=%.1f", humi, temperature_C);
    Serial.println(buffer);

    if (temperature_C > tempMax) tempMax = temperature_C;
    if (temperature_C < tempMin) tempMin = temperature_C;
    if (humi > humiMax) humiMax = humi;
    if (humi < humiMin) humiMin = humi;

    tempSum += temperature_C;
    humiSum += humi;

    unsigned int hours = seconds / 3600;
    unsigned short minutes = (seconds / 60) % 60;
    unsigned short actual_seconds = seconds % 60;

    handleOled(temperature_C, humi, tempSum / tempCount, humiSum / humiCount, tempMax, tempMin, humiMax, humiMin, hours, minutes, actual_seconds);

    String body = "temp,office=" + office + " " + buffer + " " + timeClient.getEpochTime();

    NetworkClient client;
    String footer = String(" HTTP/1.1\r\n")
        + "Host: " + String(host) + "\r\n"
        + "Authorization: Token " + token + "\r\n"
        + "Content-Type: text/plain\r\n"
        + "Content-Length: " + body.length() + "\r\n\r\n";

    // WRITE --------------------------------------------------------------------------------------------
    if (!client.connect(host, httpPort)) {
      return;
    }

    client.print("POST /api/v2/write?bucket=" + bucket + "&org=" + org + "&precision=s" + footer);
    client.print(body);
    readResponse(&client);
  }
}
