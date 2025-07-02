// Install the libraries 'Adafruit SSD1306' for the screen and 'DHT sensor library' by Adafruit for the temp sensor

#include "DHT.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_WIDTH 128 // OLED display width,  in pixels
#define OLED_HEIGHT 64 // OLED display height, in pixels

// declare an SSD1306 display object connected to I2C
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

#define DHT_PIN 3 // The Arduino Nano pin connected to DHT22 sensor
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

    // initialize OLED display with address 0x3C for 128x64
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (true);
  }

  delay(2000);         // wait for initializing
  oled.clearDisplay(); // clear display

  oled.setTextSize(2);          // text size
  oled.setTextColor(WHITE);     // text color
}

void loop() {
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
    Serial.print("humi=");
    Serial.print(humi);

    Serial.print(",");

    Serial.print("temp=");
    Serial.println(temperature_C);

    if (temperature_C > tempMax) tempMax = temperature_C;
    if (temperature_C < tempMin) tempMin = temperature_C;
    if (humi > humiMax) humiMax = humi;
    if (humi < humiMin) humiMin = humi;

    tempSum += temperature_C;
    humiSum += humi;

    oled.clearDisplay(); // clear display

    oled.setTextSize(1);          // text size
    oled.setCursor(0, 0);
    oled.println(String(temperature_C) + "C " + humi + "%"); // text to display

    //oled.setTextSize(2);          // text size
    oled.setCursor(0, 16);        // position to display
    oled.print(String("avg: ") + (tempSum / tempCount) + "C " + (humiSum / humiCount) + "%");

    oled.setCursor(0, 32);        // position to display
    oled.println(String("Max ") + tempMax + "C " + humiMax + "%");
    oled.println(String("Min ") + tempMin + "C " + humiMin + "%"); // text to display

    oled.setCursor(0, 56);
    unsigned int hours = seconds / 3600;
    unsigned short minutes = (seconds / 60) % 60;
    unsigned short actual_seconds = seconds % 60;
    oled.println(String(hours) + "h " + minutes + "m " + actual_seconds + "s");

    oled.display();               // show on OLED
  }
}
