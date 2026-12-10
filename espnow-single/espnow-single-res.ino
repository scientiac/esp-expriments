#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <ArduinoJson.h>
#include "index.h"

const char* ssid = "sixsensetech_dhrn_2.4";
const char* password = "Binam123@";

typedef struct {
  bool occlusion;
  float temperatureC;
  float humidityPct;
  bool dhtValid;
} SensorPacket;

WebServer server(80);
SensorPacket latestPacket;
volatile bool hasReceived = false;

void onDataRecv(const esp_now_recv_info* info, const uint8_t* data, int len) {
  (void)info;
  if (len == sizeof(SensorPacket)) {
    memcpy(&latestPacket, data, sizeof(SensorPacket));
    hasReceived = true;
  }
}

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleData() {
  JsonDocument doc;

  if (!hasReceived) {
    doc["Status"] = "Waiting for sender...";
  } else {
    noInterrupts();
    SensorPacket copy = latestPacket;
    interrupts();

    doc["IR Sensor (D15)"] = copy.occlusion ? "Occlusion Detected" : "No Occlusion";
    if (!copy.dhtValid) {
      doc["DHT11 (D27)"] = "Reading...";
    } else {
      doc["Temperature"] = String(copy.temperatureC, 1) + " C";
      doc["Humidity"] = String(copy.humidityPct, 0) + "%";
    }
  }

  String payload;
  serializeJson(doc, payload);
  server.send(200, "application/json", payload);
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(250);

  Serial.print("Receiver MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.print("WiFi Channel: ");
  Serial.println(WiFi.channel());
  Serial.print("Open: http://");
  Serial.println(WiFi.localIP());

  esp_now_init();
  esp_now_register_recv_cb(onDataRecv);

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
}

void loop() {
  server.handleClient();
}