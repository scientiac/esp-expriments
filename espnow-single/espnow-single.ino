#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <DHT.h>

const char* RECEIVER_MAC_STR = "D4:E9:F4:03:2D:9C";

const int IR_PIN = 15;
const int DHT_VCC_PIN = 13;
const int DHT_PIN = 27;
#define DHTTYPE DHT11

typedef struct {
  bool occlusion;
  float temperatureC;
  float humidityPct;
  bool dhtValid;
} SensorPacket;

DHT dht(DHT_PIN, DHTTYPE);
SensorPacket packet;
uint8_t receiverMac[6];
unsigned long lastSample = 0;

void parseMac(const char* s, uint8_t mac[6]) {
  unsigned int v[6];
  sscanf(s, "%x:%x:%x:%x:%x:%x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]);
  for (int i = 0; i < 6; i++) mac[i] = (uint8_t)v[i];
}

void sendSensors() {
  packet.occlusion = (digitalRead(IR_PIN) == 0);

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  packet.dhtValid = (!isnan(h) && !isnan(t));
  if (packet.dhtValid) {
    packet.humidityPct = h;
    packet.temperatureC = t;
  }

  esp_now_send(receiverMac, (uint8_t*)&packet, sizeof(packet));
}

void setup() {
  pinMode(IR_PIN, INPUT);
  pinMode(DHT_VCC_PIN, OUTPUT);
  digitalWrite(DHT_VCC_PIN, HIGH);
  delay(1000);
  dht.begin();

  parseMac(RECEIVER_MAC_STR, receiverMac);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_now_init();

  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMac, 6);
  peer.channel = 6;
  esp_now_add_peer(&peer);

  sendSensors();
}

void loop() {
  if (millis() - lastSample >= 1000) {
    lastSample = millis();
    sendSensors();
  }
}