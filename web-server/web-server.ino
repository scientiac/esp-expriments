#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include "index.h"

const char* ssid = "sixsensetech_dhrn_2.4";
const char* password = "Binam123@";

const int IR_PIN = 15;
const int DHT_VCC_PIN = 13;
const int DHT_PIN = 27;
#define DHTTYPE DHT11

DHT dht(DHT_PIN, DHTTYPE);
WebServer server(80);

const unsigned long INTERVAL_MS = 1000;
unsigned long lastSample = 0;
int lastIr = 1;
float lastTemp = NAN;
float lastHum = NAN;

void sampleSensors() {
  lastIr = digitalRead(IR_PIN);

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) {
    lastHum = h;
    lastTemp = t;
  }
}

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleData() {
  JsonDocument doc;
  doc["IR Sensor (D15)"] = (lastIr == 0) ? "Occlusion Detected" : "No Occlusion";

  if (isnan(lastTemp) || isnan(lastHum)) {
    doc["DHT11 (D27)"] = "Reading...";
  } else {
    doc["Temperature"] = String(lastTemp, 1) + " C";
    doc["Humidity"] = String(lastHum, 0) + "%";
  }

  String payload;
  serializeJson(doc, payload);
  server.send(200, "application/json", payload);
}

void setup() {
  Serial.begin(115200);

  pinMode(IR_PIN, INPUT);
  pinMode(DHT_VCC_PIN, OUTPUT);
  digitalWrite(DHT_VCC_PIN, HIGH);
  delay(1000);

  dht.begin();
  sampleSensors();
  lastSample = millis();

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(250);

  Serial.print("Open: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();

  if (millis() - lastSample >= INTERVAL_MS) {
    lastSample = millis();
    sampleSensors();
  }
}