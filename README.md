# IoT-Enabled Smart Agriculture Monitoring System

An ESP32 system that monitors farm conditions, shows them on a live dashboard and automatically controls a pump, fan and grow light. Built and tested as a **simulation** using VS Code, PlatformIO, Wokwi and Node-RED.

## Screenshots
![Wokwi circuit](doc/circuit.png)
![Dashboard](doc/dashboard_1.png)(doc/dashboard_2.png)
![Node-RED flow](doc/flow.png)
![Condition_fan ON at 35 °C](doc/condition_fan_on_1)(doc/condition_fan_on_2)(doc/condition_fan_on_3)

## Features
- Air temperature, humidity, soil temperature, soil moisture, light and tank level monitoring
- pH and EC display (simulated with potentiometers)
- Automatic irrigation, fan and grow light control
- Manual ON / OFF / AUTO control over MQTT
- Skips automatic watering when rain is likely (Open-Meteo forecast)
- Pump protection: low-tank lockout, 60 s run limit, 30 s rest

## Architecture
Sensors -> ESP32 -> Wi-Fi -> MQTT (HiveMQ) -> Node-RED dashboard
ESP32 -> relays -> pump, fan, light (LEDs in simulation)

## Components
| Part | ESP32 pin |
|---|---|
| Soil moisture (potentiometer in simulation) | 34 |
| LDR | 35 |
| pH / EC (potentiometers) | 32 / 33 |
| DHT22 | 4 |
| DS18B20 | 5 |
| HC-SR04 | TRIG 18, ECHO 19 |
| Pump / fan / light relay | 25 / 26 / 27 |

## Control logic
| Condition | Action |
|---|---|
| Soil < 35% and light >= 30% | Pump starts |
| Soil >= 55% | Pump stops |
| Rain probability >= 60% | Automatic watering skipped |
| Tank < 10% | Pump locked off |
| Temperature >= 32 °C / <= 29 °C | Fan on / off |
| Light < 30% | Grow light on |

## How to run
1. Install VS Code with the PlatformIO IDE and Wokwi Simulator extensions, plus Node.js.
2. Set a unique MQTT topic in `include/config.h` and `node-red/flows.json`.
3. Run `pio run`, then F1 > Wokwi: Start Simulator.
4. Run `npm install -g node-red`, then `node-red`.
5. Install `node-red-dashboard`, import `node-red/flows.json`, set your latitude and longitude, and Deploy.
6. Open http://localhost:1880/ui

## Limitations and future scope
Not yet tested on real hardware. The public MQTT broker has no security. Future work: real sensor calibration, private broker with TLS, LoRa, TinyML, Grafana.
