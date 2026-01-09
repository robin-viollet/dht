// Install the library 'DHT sensor library' by Adafruit for the temp sensor

#include "DHT.h"
#include <Wire.h>

#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

#define DHT_PIN 2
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

#ifndef STASSID
#define STASSID "SSID"
#define STAPSK "PASSWORD"
#endif

const char* ssid = STASSID;
const char* password = STAPSK;

ESP8266WebServer server(80);

void handleRoot() {
  digitalWrite(LED_BUILTIN, 0);
  server.send(200, "text/plain", "hello from esp8266!\r\n");
  digitalWrite(LED_BUILTIN, 1);
}

void handleTemp() {
  tempCount++;
  humiCount++;

  // wait a few seconds between measurements.
  seconds += 2;

  // read humidity
  float humi  = dht22.readHumidity();
  // read temperature as Celsius
  float temperature_C = dht22.readTemperature();
  // read temperature as Fahrenheit
  float temperature_F = dht22.readTemperature(true);

  // check if any reads failed
  if (isnan(humi) || isnan(temperature_C) || isnan(temperature_F)) {
    server.send(404, "text/plain", "Failed to read from DHT sensor!\r\n");
  } else {
    // print("humi=");
    // print(humi);

    // print(",");

    // print("temp=");
    // println(temperature_C);

    // if (temperature_C > tempMax) tempMax = temperature_C;
    // if (temperature_C < tempMin) tempMin = temperature_C;
    // if (humi > humiMax) humiMax = humi;
    // if (humi < humiMin) humiMin = humi;

    // tempSum += temperature_C;
    // humiSum += humi;

    // println(String(temperature_C) + "C " + humi + "%"); // text to display

    // print(String("avg: ") + (tempSum / tempCount) + "C " + (humiSum / humiCount) + "%");

    // println(String("Max ") + tempMax + "C " + humiMax + "%");
    // println(String("Min ") + tempMin + "C " + humiMin + "%"); // text to display

    // unsigned int hours = seconds / 3600;
    // unsigned short minutes = (seconds / 60) % 60;
    // unsigned short actual_seconds = seconds % 60;
    // println(String(hours) + "h " + minutes + "m " + actual_seconds + "s");
    server.send(200, "text/plain", String("humi=") + humi + ",temp=" + temperature_C + "\r\n");
  }
}

void handleNotFound() {
  digitalWrite(LED_BUILTIN, 0);
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  for (uint8_t i = 0; i < server.args(); i++) { message += " " + server.argName(i) + ": " + server.arg(i) + "\n"; }
  server.send(404, "text/plain", message);
  digitalWrite(LED_BUILTIN, 1);
}

void setup() {
  dht22.begin();

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, 1);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_BUILTIN, 0);
    delay(1000);
    digitalWrite(LED_BUILTIN, 1);
    delay(1000);
  }

  if (MDNS.begin("esp8266")) {
    digitalWrite(LED_BUILTIN, 0);
    delay(1000);
    digitalWrite(LED_BUILTIN, 1);
    delay(250);
    digitalWrite(LED_BUILTIN, 0);
    delay(1000);
    digitalWrite(LED_BUILTIN, 1);
    delay(250);
  }

  server.on("/", handleRoot);

  server.on("/inline", []() {
    server.send(200, "text/plain", "this works as well");
  });

  server.on("/temp", handleTemp);

  server.on("/gif", []() {
    static const uint8_t gif[] PROGMEM = {
      0x47, 0x49, 0x46, 0x38, 0x37, 0x61, 0x10, 0x00, 0x10, 0x00, 0x80, 0x01,
      0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x2c, 0x00, 0x00, 0x00, 0x00,
      0x10, 0x00, 0x10, 0x00, 0x00, 0x02, 0x19, 0x8c, 0x8f, 0xa9, 0xcb, 0x9d,
      0x00, 0x5f, 0x74, 0xb4, 0x56, 0xb0, 0xb0, 0xd2, 0xf2, 0x35, 0x1e, 0x4c,
      0x0c, 0x24, 0x5a, 0xe6, 0x89, 0xa6, 0x4d, 0x01, 0x00, 0x3b
    };
    char gif_colored[sizeof(gif)];
    memcpy_P(gif_colored, gif, sizeof(gif));
    // Set the background to a random set of colors
    gif_colored[16] = (int) cos(millis()) % 256;
    gif_colored[17] = (int) sin(millis()) % 256;
    gif_colored[18] = millis() % 256;
    server.send(200, "image/gif", gif_colored, sizeof(gif_colored));
  });

  server.onNotFound(handleNotFound);

  /////////////////////////////////////////////////////////
  // Hook examples

  // server.addHook([](const String& method, const String& url, WiFiClient* client, ESP8266WebServer::ContentTypeFunction contentType) {
  //   (void)method;       // GET, PUT, ...
  //   (void)url;          // example: /root/myfile.html
  //   (void)client;       // the webserver tcp client connection
  //   (void)contentType;  // contentType(".html") => "text/html"
  //   return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
  // });

  // server.addHook([](const String&, const String& url, WiFiClient*, ESP8266WebServer::ContentTypeFunction) {
  //   if (url.startsWith("/fail")) {
  //     return ESP8266WebServer::CLIENT_MUST_STOP;
  //   }
  //   return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
  // });

  // Hook examples
  /////////////////////////////////////////////////////////

  server.begin();
  
  digitalWrite(LED_BUILTIN, 0);
  delay(100);
  digitalWrite(LED_BUILTIN, 1);
  delay(250);
  digitalWrite(LED_BUILTIN, 0);
  delay(100);
  digitalWrite(LED_BUILTIN, 1);
  delay(250);
  digitalWrite(LED_BUILTIN, 0);
}

void loop() {
  server.handleClient();
  MDNS.update();
}
