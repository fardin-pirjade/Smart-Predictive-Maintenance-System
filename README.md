# Smart Predictive Maintenance System

> Full documentation in progress. Photos, CAD files and results will be added soon.

Low-cost industrial IoT system that monitors a motor's **temperature, vibration and current** and flags faults before they cause a breakdown.

<p align="center"><img src="docs/assets/system-architecture.png" width="70%" alt="System architecture: ESP32-C3 sensor nodes, ESP-NOW, ESP32 + STM32 gateway, Firebase, backend, Isolation Forest model, dashboard"/></p>

## Development Stages

| Stage | Hardware | Summary |
|---|---|---|
| **Prototype** | TI **Tiva C EK-TM4C123GXL** LaunchPad (ARM Cortex-M4F) + ESP32 | Wired sensors, single controller, local web dashboard on the ESP32 |
| **Final system** | ESP32-C3 sensor nodes → ESP32 + STM32 gateway | Wireless nodes over ESP-NOW with edge preprocessing, gateway with TFT and buzzer, cloud upload and anomaly detection |

### Prototype

Stripboard build with the Tiva C LaunchPad and an ESP32, a DS18B20 temperature probe, an ACS712 current sensor and an MPU6050 accelerometer on a small DC motor with a fan as the test load. Green, yellow and red LEDs and a buzzer give local status. The ESP32 serves a live dashboard showing vibration, temperature and current with a Normal / Warning / Failed status.

<table>
<tr>
<td width="50%"><img src="docs/assets/prototype/prototype-hardware.jpg" width="100%" alt="Prototype hardware: Tiva C LaunchPad, ESP32, sensors and test motor on stripboard"/><p align="center"><sub>Prototype hardware</sub></p></td>
<td width="50%"><img src="docs/assets/prototype/prototype-dashboard.jpg" width="100%" alt="Prototype live dashboard: system status, vibration, temperature and current charts"/><p align="center"><sub>Live dashboard served by the ESP32</sub></p></td>
</tr>
</table>

### Final System

Wireless sensor nodes in 3D-printed housings mount directly on DC gear motors and send temperature, vibration and current readings over ESP-NOW. The edge gateway, in its own 3D-printed enclosure, shows live vibration (mm/s RMS), temperature (°C) and current (mA RMS) on a TFT display, raises on-screen warnings such as *Motor load increasing* and drives a local buzzer. A speed controller with a potentiometer varies the motor load for testing. Data flows to the cloud and on to the web dashboard for health scoring, anomaly alerts and trend analysis.

<p align="center"><img src="docs/assets/final/final-hardware.jpg" width="85%" alt="Final system: 3D-printed edge gateway with TFT display, ESP32-C3 sensor nodes mounted on DC motors, speed controller and web dashboard on a laptop"/></p>
<p align="center"><sub>Edge gateway with TFT, sensor nodes on the motors, and the web dashboard</sub></p>

**Web dashboard** (built by teammates): overall health score, live sensor data with thresholds, predicted failure modes with probabilities, maintenance history, and trend forecasts.

<table>
<tr>
<td width="33%" valign="top"><img src="docs/assets/final/final-dashboard.jpg" width="100%" alt="Dashboard: device health, live sensor data and active alerts"/><p align="center"><sub>Dashboard and alerts</sub></p></td>
<td width="33%" valign="top"><img src="docs/assets/final/final-device-detail.jpg" width="100%" alt="Device detail: real-time features, maintenance history and trend forecasts"/><p align="center"><sub>Device detail and forecasts</sub></p></td>
<td width="33%" valign="top"><img src="docs/assets/final/final-analytics.jpg" width="100%" alt="Analytics: sensor trends, heatmaps and trend analysis"/><p align="center"><sub>Analytics</sub></p></td>
</tr>
</table>

### Mechanical Design

Enclosures for the edge gateway and the three sensor nodes were designed in Onshape and 3D-printed. Each node housing has a snap-fit lid and is labelled with what it reports (*Temp Mean*, *Vib RMS*, *Current RMS*). STEP and STL files are in [`hardware/mechanical`](hardware/mechanical); click an STL on GitHub to view it in 3D.

<table>
<tr>
<td width="25%" align="center"><img src="docs/assets/cad/main-system.png" width="100%" alt="Edge gateway enclosure"/><br/><sub>Edge gateway</sub></td>
<td width="25%" align="center"><img src="docs/assets/cad/temperature-node.png" width="100%" alt="Temperature node housing"/><br/><sub>Temperature node</sub></td>
<td width="25%" align="center"><img src="docs/assets/cad/vibration-node.png" width="100%" alt="Vibration node housing"/><br/><sub>Vibration node</sub></td>
<td width="25%" align="center"><img src="docs/assets/cad/current-node.png" width="100%" alt="Current node housing"/><br/><sub>Current node</sub></td>
</tr>
</table>

## Firmware

| Folder | Stage | What it does |
|---|---|---|
| [`final/PdM_xiao_code`](firmware/final/PdM_xiao_code) | Final | ESP32-C3 temperature node: reads a TMP117 over I²C, averages over a 5 s window and sends the result over ESP-NOW |
| [`final/PDM_ESP32_new`](firmware/final/PDM_ESP32_new) | Final | ESP32 gateway: receives ESP-NOW packets from 3 nodes, forwards them to the STM32 over UART, shows the result on a TFT |
| [`final/Pdm_Esp32_test`](firmware/final/Pdm_Esp32_test) | Final | UART link test between the ESP32 gateway and the STM32 |
| [`prototype/PdM`](firmware/prototype/PdM) | Prototype | MPU6050 vibration, DS18B20 temperature and ACS712 current, buzzer alarm, live web dashboard served by the ESP32 |
| [`prototype/PdM_Final`](firmware/prototype/PdM_Final) | Prototype | Extended prototype: status LEDs, Normal / Warning / Failed counters, redesigned dashboard |
| [`experiments/PdM_ML_Model_Test`](firmware/experiments/PdM_ML_Model_Test) | Experiment | TensorFlow Lite Micro inference test on the ESP32 with sample inputs (needs `model_data.h`, not included) |

Wi-Fi credentials are replaced with `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`; set your own before flashing.

## Repository Structure

```
├── firmware/
│   ├── final/          ESP32-C3 sensor node, ESP32 gateway, UART test
│   ├── prototype/      single-board prototype with web dashboard
│   └── experiments/    TinyML inference test
├── hardware/
│   ├── kicad/          KiCad project files
│   ├── mechanical/     enclosure CAD: step/ and stl/
│   └── outputs/        schematic.pdf · gerbers.zip · bom.csv
├── software/           cloud, backend, ML model and dashboard
├── docs/
│   ├── assets/         architecture diagram, photos, renders
│   └── project.json    banner and diagram content
└── tools/              make_assets.py
```

← [Back to profile](https://github.com/fardin-pirjade)
