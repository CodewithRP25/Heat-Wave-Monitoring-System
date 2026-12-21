
// #include <WiFi.h>
// #include <HTTPClient.h>
// #include <DHT.h>

// #define DHTPIN 4
// #define DHTTYPE DHT11

// #include "secrets.h"

// // Replace with your laptop's Wi-Fi IPv4 address
// const char* serverUrl =
//   "http://192.168.0.128:3001/api/sensor-data";

// DHT dht(DHTPIN, DHTTYPE);

// void setup() {
//   Serial.begin(115200);
//   dht.begin();

//   WiFi.begin(ssid, password);
//   Serial.print("Connecting to Wi-Fi");

//   while (WiFi.status() != WL_CONNECTED) {
//     delay(500);
//     Serial.print(".");
//   }

//   Serial.println("\nWi-Fi connected!");
//   Serial.println(WiFi.localIP());
// }

// void loop() {
//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("Wi-Fi disconnected");
//     delay(5000);
//     return;
//   }

//   float temperature = dht.readTemperature();
//   float humidity = dht.readHumidity();

//   if (isnan(temperature) || isnan(humidity)) {
//     Serial.println("DHT11 reading failed");
//     delay(5000);
//     return;
//   }

//   HTTPClient http;
//   http.begin(serverUrl);
//   http.addHeader("Content-Type", "application/json");

//   // Backend can assign the timestamp when receiving the reading.
//   String payload = "{\"device_id\":\"ESP32_01\",\"temperature\":";
//   payload += String(temperature, 1);
//   payload += ",\"humidity\":";
//   payload += String(humidity, 1);
//   payload += "}";

//   Serial.println("Sending:");
//   Serial.println(payload);

//   int httpCode = http.POST(payload);

//   Serial.print("HTTP response: ");
//   Serial.println(httpCode);

//   if (httpCode > 0) {
//     Serial.println(http.getString());
//   } else {
//     Serial.println(http.errorToString(httpCode));
//   }

//   http.end();
//   delay(10000);
// } THIS ONE IS OLD ONE 




#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <DHT.h>
#include "secrets.h"

#define DHTPIN 4
#define DHTTYPE DHT11

// Your laptop's IPv4 (ip -4 addr), port 3000 (relay skipped)
const char* serverUrl = "http://heat-wave-monitoring-system.onrender.com/api/sensor-data";

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(0, INPUT_PULLUP);                       // BOOT button
  WiFiManager wm;
  if (digitalRead(0) == LOW) wm.resetSettings();  // hold BOOT + press reset = forget saved WiFi
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("HeatWave-Setup")) ESP.restart();

  Serial.println("Wi-Fi connected!");
  Serial.println(WiFi.localIP());
}

void loop() {
  static int fails = 0;
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    if (++fails >= 12) ESP.restart();             // ~1 min offline, reboot into setup
    delay(5000);
    return;
  }
  fails = 0;

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 reading failed");
    delay(5000);
    return;
  }

  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", apiKey);

  String payload = "{\"device_id\":\"ESP32_01\",\"temperature\":";
  payload += String(temperature, 1);
  payload += ",\"humidity\":";
  payload += String(humidity, 1);
  payload += "}";

  Serial.println("Sending:");
  Serial.println(payload);

  int httpCode = http.POST(payload);
  Serial.print("HTTP response: ");
  Serial.println(httpCode);

  if (httpCode > 0) Serial.println(http.getString());
  else Serial.println(http.errorToString(httpCode));

  http.end();
  delay(10000);
}