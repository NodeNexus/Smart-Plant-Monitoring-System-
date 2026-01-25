/*
 * ESP32 smart plant monitor
 * Waters in short bursts when the soil is dry, then lets the water soak in.
 * Watering works without Wi-Fi. The web page is a bonus.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "page.h"
#if __has_include("secrets.h")
#include "secrets.h"  // your Wi-Fi details, kept out of Git
#else
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif

constexpr uint8_t DHT_PIN = 4, SOIL_PIN = 34, PUMP_PIN = 25;

// Calibrate for your probe: note the printed mV in dry air, then in a glass of water.
// Most probes read HIGHER when dry. If yours is the other way round, just swap the numbers.
constexpr float SOIL_DRY_MV = 2600, SOIL_WET_MV = 1100;

constexpr float WATER_BELOW_PCT = 30;
constexpr uint32_t BURST_MS = 4000;            // one watering
constexpr uint32_t SOAK_MS = 3UL * 60000;      // wait before trusting the probe again
constexpr uint8_t MAX_DRY_BURSTS = 5;          // still dry after this many: the tank is probably empty

DHT dht(DHT_PIN, DHT11);
WebServer server(80);
float temperature = NAN, humidity = NAN, soil = NAN;
uint32_t soilMv = 0, pumpStartedAt = 0, pumpStoppedAt = 0;
uint32_t waterings = 0;
uint8_t dryBursts = 0;
bool pumpOn = false, everWatered = false;

void readSensors() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  uint32_t total = 0;
  for (int i = 0; i < 16; i++) total += analogReadMilliVolts(SOIL_PIN);
  soilMv = total / 16;
  if (soilMv < 100 || soilMv > 3100) soil = NAN;  // probe unplugged or shorted
  else soil = constrain((SOIL_DRY_MV - soilMv) / (SOIL_DRY_MV - SOIL_WET_MV) * 100.0f, 0.0f, 100.0f);
  Serial.printf("%.0f C, %.0f %%, soil %.0f %% (%lu mV)\n", temperature, humidity, soil, (unsigned long)soilMv);
}

void startPump() {
  pumpOn = true;
  everWatered = true;
  pumpStartedAt = millis();
  waterings++;
  digitalWrite(PUMP_PIN, HIGH);
}

void runPump() {
  if (pumpOn) {
    if (millis() - pumpStartedAt < BURST_MS) return;
    pumpOn = false;
    pumpStoppedAt = millis();
    digitalWrite(PUMP_PIN, LOW);
    return;
  }
  if (soil >= WATER_BELOW_PCT) dryBursts = 0;
  const bool soaking = everWatered && millis() - pumpStoppedAt < SOAK_MS;
  if (soil < WATER_BELOW_PCT && !soaking && dryBursts < MAX_DRY_BURSTS) {
    dryBursts++;
    startPump();
  }
}

const char *statusText() {
  if (pumpOn) return "Watering.";
  if (isnan(soil)) return "The soil probe is not answering, so watering is paused.";
  if (dryBursts >= MAX_DRY_BURSTS && soil < WATER_BELOW_PCT) return "Still dry after five waterings. Check the water tank.";
  if (soil < WATER_BELOW_PCT) return "Letting the last watering soak in.";
  return "Moist enough.";
}

// Everything else keeps working without Wi-Fi. This only prints the address when it connects.
void reportWifi() {
  static bool wasUp = false;
  const bool up = WiFi.status() == WL_CONNECTED;
  if (up && !wasUp) Serial.printf("Open http://%s\n", WiFi.localIP().toString().c_str());
  wasUp = up;
}

void setup() {
  Serial.begin(115200);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(PUMP_PIN, OUTPUT);
  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, []() {
    JsonDocument doc;
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["soil"] = soil;
    doc["pump"] = pumpOn;
    doc["waterings"] = waterings;
    doc["status"] = statusText();
    String body;
    serializeJson(doc, body);
    server.send(200, "application/json", body);
  });
  server.on("/api/water", HTTP_POST, []() {
    if (pumpOn) {
      server.send(409, "text/plain", "Already watering.");
      return;
    }
    dryBursts = 0;
    startPump();
    server.send(200, "text/plain", "Watering once.");
  });
  server.begin();
}

void loop() {
  static uint32_t lastRead = -3000;
  server.handleClient();
  reportWifi();
  if (!pumpOn && millis() - lastRead >= 3000) {
    lastRead = millis();
    readSensors();
  }
  runPump();
  delay(2);
}
