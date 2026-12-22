#pragma once
// Network (Wokwi's virtual Wi-Fi; change for real hardware)
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""
#define MQTT_HOST "broker.hivemq.com"   // public test broker: anyone can read/write
#define MQTT_PORT 1883
#define TOPIC "farm/change-me-7391/node1" // make unique; match in Node-RED
#define TS_API_KEY ""                    // ThingSpeak write key (empty = off)

// Pins (analog inputs use ADC1, which works with Wi-Fi on)
#define PIN_SOIL 34
#define PIN_LDR 35
#define PIN_PH 32
#define PIN_EC 33
#define PIN_DHT 4
#define PIN_DS18B20 5
#define PIN_PUMP 25
#define PIN_FAN 26
#define PIN_LIGHT 27
#define PIN_TRIG 18
#define PIN_ECHO 19

// Wokwi relay is active-HIGH. Many real opto relay boards are active-LOW: set LOW.
#define RELAY_ON HIGH

// Soil calibration. Simulation: pot 0 = dry, 4095 = wet.
// Real capacitive sensor reads HIGHER when dry: measure, e.g. DRY 3200, WET 1300.
#define SOIL_DRY 0
#define SOIL_WET 4095

// Rules
#define SOIL_ON_PCT 35
#define SOIL_OFF_PCT 55
#define LIGHT_MIN_PCT 30      // water only in daylight
#define TANK_MIN_PCT 10
#define TANK_DEPTH_CM 100.0
#define FAN_ON_C 32.0
#define FAN_OFF_C 29.0
#define PUMP_MAX_MS 60000UL   // dry-run / stuck sensor protection
#define PUMP_REST_MS 30000UL
