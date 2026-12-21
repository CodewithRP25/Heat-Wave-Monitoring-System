#include <WiFiClientSecure.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <DHT.h>
#include "secrets.h"

#define DHTPIN 4
#define DHTTYPE DHT11
#define BUZZER 18
const float WARN_C = 35.0;    // keep equal to the dashboard thresholds
const float DANGER_C = 40.0;
const char* serverUrl = "https://heat-wave-monitoring-system.onrender.com/api/sensor-data";

DHT dht(DHTPIN, DHTTYPE);
WiFiClientSecure client; 

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(BUZZER, OUTPUT);
  client.setInsecure(); // shortcut: no certificate check, add the root cert if this matters
  pinMode(0, INPUT_PULLUP);                       // BOOT button
  WiFiManager wm;
  if (digitalRead(0) == LOW) wm.resetSettings();  // hold BOOT + press reset = forget saved WiFi
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("HeatWave-Setup")) ESP.restart();

  Serial.println("Wi-Fi connected!");
  Serial.println(WiFi.localIP());
}
void beep(int n) {
  for (int i = 0; i < n; i++) {
    digitalWrite(BUZZER, HIGH); delay(200);
    digitalWrite(BUZZER, LOW);  delay(200);
  }
}
void loop() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 reading failed");
    delay(5000);
    return;
  }

  if (temperature >= DANGER_C) beep(3);
  else if (temperature >= WARN_C) beep(1);

  static int fails = 0;
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected");
    if (++fails >= 12) ESP.restart();             // ~1 min offline, reboot into setup
    delay(5000);
    return;
  }
  fails = 0;

  HTTPClient http;
  http.setTimeout(15000);
  http.begin(client, serverUrl);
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
// void loop() {
//   static int fails = 0;
//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("Wi-Fi disconnected");
//     if (++fails >= 12) ESP.restart();             // ~1 min offline, reboot into setup
//     delay(5000);
//     return;
//   }
//   fails = 0;

//   float temperature = dht.readTemperature();
//   float humidity = dht.readHumidity();

//   if (isnan(temperature) || isnan(humidity)) {
//     Serial.println("DHT11 reading failed");
//     delay(5000);
//     return;
//   }

//   HTTPClient http;
//   http.setTimeout(15000);
//   http.begin(client, serverUrl);
//   http.addHeader("Content-Type", "application/json");
//   http.addHeader("x-api-key", apiKey);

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

//   if (httpCode > 0) Serial.println(http.getString());
//   else Serial.println(http.errorToString(httpCode));

//   http.end();
//   delay(10000);
// }