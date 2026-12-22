#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"

DHT dht(PIN_DHT, DHT22);
OneWire oneWire(PIN_DS18B20);
DallasTemperature soilProbe(&oneWire);
WiFiClient net;
PubSubClient mqtt(net);

enum Mode { AUTO, FORCE_ON, FORCE_OFF };
Mode pumpMode = AUTO, fanMode = AUTO, lightMode = AUTO;
bool pumpOn = false, fanOn = false, lightOn = false, rain = false;
unsigned long pumpStart = 0, pumpStop = 0, lastRead = 0, lastTry = 0, lastCloud = 0;

void relay(int pin, bool on) { digitalWrite(pin, on ? RELAY_ON : !RELAY_ON); }

void onMessage(char* topic, byte* data, unsigned int len) {
  String t = topic, v;
  for (unsigned int i = 0; i < len; i++) v += (char)data[i];
  if (t.endsWith("/rain")) { rain = (v == "1"); return; }
  Mode m;
  if (v == "ON") m = FORCE_ON;
  else if (v == "OFF") m = FORCE_OFF;
  else if (v == "AUTO") m = AUTO;
  else return;
  if (t.endsWith("/pump")) pumpMode = m;
  if (t.endsWith("/fan")) fanMode = m;
  if (t.endsWith("/light")) lightMode = m;
}

void connectNet() {   // non-blocking: local rules keep running while offline
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (millis() - lastTry < 5000) return;
  lastTry = millis();
  String id = "farm-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(id.c_str())) mqtt.subscribe(TOPIC "/cmd/#");
}

float tankPercent() {
  digitalWrite(PIN_TRIG, LOW); delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000);
  if (us == 0) return 0;              // no echo: treat as empty (fail safe)
  float cm = us / 58.0;
  return constrain((TANK_DEPTH_CM - cm) * 100.0 / TANK_DEPTH_CM, 0.0, 100.0);
}

void controlPump(int soil, int light, float tank) {
  bool want = pumpOn;
  if (soil >= SOIL_OFF_PCT) want = false;
  else if (soil < SOIL_ON_PCT && light >= LIGHT_MIN_PCT) want = true;
  if (rain) want = false;
  if (pumpMode == FORCE_ON) want = true;
  if (pumpMode == FORCE_OFF) want = false;
  // Safety limits override everything, including manual commands
  if (tank < TANK_MIN_PCT) want = false;
  if (pumpOn && millis() - pumpStart >= PUMP_MAX_MS) want = false;
  if (!pumpOn && pumpStop && millis() - pumpStop < PUMP_REST_MS) want = false;
  if (want != pumpOn) {
    if (want) pumpStart = millis(); else pumpStop = millis();
    pumpOn = want;
    relay(PIN_PUMP, pumpOn);
  }
}

void sendThingSpeak(float t, float h, int soil, int light, float tank) {
  if (!strlen(TS_API_KEY) || millis() - lastCloud < 20000) return;
  lastCloud = millis();
  String url = String("http://api.thingspeak.com/update?api_key=") + TS_API_KEY +
    "&field1=" + t + "&field2=" + h + "&field3=" + soil + "&field4=" + light +
    "&field5=" + tank + "&field6=" + (int)pumpOn;
  HTTPClient http;
  http.begin(url);
  http.GET();
  http.end();
}

void setup() {
  Serial.begin(115200);
  for (int p : {PIN_PUMP, PIN_FAN, PIN_LIGHT}) {
    digitalWrite(p, !RELAY_ON);
    pinMode(p, OUTPUT);
    relay(p, false);
  }
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  dht.begin();
  soilProbe.begin();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(512);
}

void loop() {
  connectNet();
  mqtt.loop();
  if (millis() - lastRead < 3000) return;
  lastRead = millis();

  float t = dht.readTemperature(), h = dht.readHumidity();
  soilProbe.requestTemperatures();
  float soilT = soilProbe.getTempCByIndex(0);
  int soil = constrain(map(analogRead(PIN_SOIL), SOIL_DRY, SOIL_WET, 0, 100), 0L, 100L);
  int light = 100 - analogRead(PIN_LDR) * 100 / 4095;  // LDR output falls as light rises
  float ph = analogRead(PIN_PH) * 14.0 / 4095;          // simulated
  float ec = analogRead(PIN_EC) * 5.0 / 4095;           // simulated, mS/cm
  float tank = tankPercent();
  bool dhtOk = !isnan(t) && !isnan(h);
  if (!dhtOk) { t = -1; h = -1; }

  controlPump(soil, light, tank);
  if (dhtOk) {
    if (t >= FAN_ON_C) fanOn = true;
    else if (t <= FAN_OFF_C) fanOn = false;
  }
  lightOn = light < LIGHT_MIN_PCT;
  relay(PIN_FAN, fanMode == AUTO ? fanOn : fanMode == FORCE_ON);
  relay(PIN_LIGHT, lightMode == AUTO ? lightOn : lightMode == FORCE_ON);

  char msg[384];
  snprintf(msg, sizeof(msg),
    "{\"temp\":%.1f,\"hum\":%.1f,\"soilTemp\":%.1f,\"soil\":%d,\"light\":%d,"
    "\"ph\":%.2f,\"ec\":%.2f,\"tank\":%.0f,\"pump\":%d,\"fan\":%d,\"lamp\":%d,\"rain\":%d}",
    t, h, soilT, soil, light, ph, ec, tank, pumpOn,
    digitalRead(PIN_FAN) == RELAY_ON, digitalRead(PIN_LIGHT) == RELAY_ON, rain);
  Serial.println(msg);
  if (mqtt.connected()) mqtt.publish(TOPIC "/data", msg);
  if (WiFi.status() == WL_CONNECTED) sendThingSpeak(t, h, soil, light, tank);
}
