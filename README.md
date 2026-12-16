# BIPODNET — Offline-First Emergency Flood & Disaster Mesh Network

> **Built for Assam Floods:** Zero-internet, zero-cell-tower multi-hop SOS network with Store-and-Forward resilience, Bluetooth Offline PWA, multilingual rescue triage (Assamese / Hindi / English), and automatic Cloud Relief HQ sync.

[![Live PWA](https://img.shields.io/badge/Live_App-Vercel_HTTPS-000000?style=for-the-badge&logo=vercel)](bipod-net.vercel.app)
[![Hardware](https://img.shields.io/badge/Hardware-ESP32_Multi--Hop_Mesh-ef4444?style=for-the-badge)](./Firmware)
[![Offline First](https://img.shields.io/badge/Mode-Airplane_Mode_+_BLE-10b981?style=for-the-badge)](./web)

---

## 1. The Problem
During Assam's annual Brahmaputra floods, electrical grids and mobile telecom towers are the first infrastructure to fail—leaving trapped households with **no way to call for boats or medical aid** and leaving local rescue volunteers blind to which families face rising water first.

## 2. The Solution — BIPODNET
**BIPODNET** is a low-cost (< ₹2,000) hardware + software emergency rescue network that operates completely independently of telecom networks:

* **Zero Telecom Dependency:** ESP32 nodes communicate peer-to-peer over **ESP-NOW** (100–200 m urban/indoor per hop, 300–400 m clear line-of-sight; modular upgrade path to **LoRa** for 500 m–1,000+ m per hop).
* **End-to-End Victim Confirmation (ACK):** When Node C receives an SOS, an acknowledgment hops all the way back to Node A, turning the family's LED **solid green** so they know rescue has received their call.
* **Store-and-Forward Outage Resilience:** If the rescue gateway (Node C) loses power or goes out of range, the intermediate relay (Node B) queues incoming alerts in memory, blinks its status LED, and automatically flushes every stored SOS the moment Node C returns.
* **Auto Flood-Water Detection:** A moisture probe on Node A automatically triggers a `CRITICAL` flood alert if water enters the house while elderly or sleeping residents cannot reach the SOS button.
* **Offline-First Multilingual Rescue App:** Node C bridges live mesh packets over **Bluetooth (BLE)** to a responder's smartphone running in **full Airplane Mode** (Service Worker + IndexedDB). Supports **অসমীয়া (Assamese), हिन्दी (Hindi), and English**, voice/siren alerts, and an **`A+` High-Contrast Sunlight Mode** for outdoor rescue boats.
* **Automatic Cloud HQ Sync:** The instant a rescue phone regains 4G connectivity, all locally queued SOS and dispatch logs automatically sync to the **FastAPI Cloud Relief HQ** backend for ASDMA coordination.

---

## 3. Live Deployment & Demo Videos

| Resource | Link |
| :--- | :--- |
| **Live Web App (Vercel HTTPS)** | [Open BIPODNET PWA](PASTE_YOUR_VERCEL_URL_HERE) |
| **Demo Video 1 — Full End-to-End System** | [Watch Video 1](PASTE_VIDEO_1_LINK_HERE) |
| **Demo Video 2 — Node C Gateway & Offline App** | [Watch Video 2](PASTE_VIDEO_2_LINK_HERE) |
| **Demo Video 3 — Node-by-Node Hardware Breakdown** | [Watch Video 3](PASTE_VIDEO_3_LINK_HERE) |

---

## 4. System Architecture

```text
[ NODE A: House #101 ]            [ NODE B: Relay #102 ]            [ NODE C: Responder Gateway ]
 Seeed XIAO ESP32-S3               ESP32 Classic                     ESP32-S3-N16R8 + 0.96" OLED
 - Boat & Medical SOS Buttons      - Store-and-Forward Queue (10)    - Auto-I2C OLED Telemetry
 - Auto Flood Moisture Probe       - Duplicate Suppression           - Buzzer + RGB Alert LED
 - Red/Green ACK LEDs + Siren      - Local House #102 Medical SOS    - Clear (41) / Re-Push (42)
           │                                 │                                  │
           ├──── ESP-NOW Multi-Hop (Ch 1) ──►├──── ESP-NOW + ACK Return ───────►│
           ◄────────── End-to-End ACK ───────◄────────── Gateway ACK ───────────┤
                                                                                │
                                                                 Web Bluetooth (BLE GATT)
                                                                 (Phone in Airplane Mode)
                                                                                ▼
                                                                   [ Responder Android PWA ]
                                                                   - Offline Service Worker
                                                                   - IndexedDB Triage Queue
                                                                   - Assamese / Hindi / EN
                                                                                │
                                                                   Auto-Sync when 4G returns
                                                                                ▼
                                                                  [ FastAPI Cloud Relief HQ ]
                                                                   - /api/sync & /api/metrics
                                                                   - Deployed on Vercel
```

---

## 5. Hardware & Pin Mapping

| Node | Board | Role | Key Pinout |
| :--- | :--- | :--- | :--- |
| **Node A (`#101`)** | Seeed Studio XIAO ESP32-S3 | Family SOS + Auto Flood Sensor | `D0` Red LED, `D1` Green ACK LED, `D3` Boat SOS, `D4` Medical SOS, `D5` Passive Buzzer, `D8` Water Sensor `AO` |
| **Node B (`#102`)** | ESP32 Classic | Store-and-Forward Mesh Relay | `GPIO 0` (`BOOT`) Medical SOS, `GPIO 2` Queue Status Blue LED |
| **Node C (`GW`)** | ESP32-S3-N16R8 | Responder Gateway + BLE Server | `GPIO 41` Clear/Mute, `GPIO 42` Re-Push BLE, `GPIO 2` Active Buzzer, `GPIO 48` RGB LED, Auto-Scan I2C OLED (`0x3C`/`0x3D`) |

---

## 6. Proof of Work — Build & GPS-Tagged Field Photos

> Authentic hardware build and GPS-verified testing logs captured during development in Assam.

| Hardware Build & Wiring | GPS-Tagged Build Verification |
| :---: | :---: |
| ![Hardware Build 1/GPS Photo](./assets/build_1.jpg) | 
| ![Hardware Build 2/GPS Photo](./assets/build_2.jpg) | 

| Offline PWA UI (Airplane Mode + BLE) | Performance / Gateway Telemetry |
| :---: | :---: |
| ![Offline Phone UI](./assets/ui_phone.jpg) | 

---

## 7. Repository Structure

```text
BipodNet/
├── Firmware/
│   ├── node_a_sos.ino          # House #101 SOS, Siren, Water Probe & ACK Handler
│   ├── node_b_relay.ino        # Store-and-Forward Relay + Retry Queue
│   └── node_c_gateway.ino      # ESP-NOW Receiver, OLED Telemetry & BLE GATT Server
├── web/
│   ├── main.py                 # FastAPI Backend (/api/sync, /api/metrics, static mount)
│   ├── requirements.txt        # fastapi, uvicorn, pydantic
│   └── static/
│       ├── index.html          # Multilingual Tactical Dispatch UI
│       ├── style.css           # Dark Theme + High-Contrast Outdoor Sunlight Mode (A+)
│       ├── app.js              # Web Bluetooth, IndexedDB Queue, Priority Triage, Voice
│       ├── sw.js               # Service Worker for 100% Offline Airplane-Mode Load
│       └── manifest.json       # Installable PWA Manifest
├── assets/                     # Hardware build photos & GPS verification images
└── README.md
```

---

## 8. Quick Setup & Deployment

### A. Flash Hardware Firmware
1. Open Arduino IDE with **ESP32 Board Manager** and install **Adafruit GFX** + **Adafruit SSD1306**.
2. Flash `Firmware/node_a_sos.ino` to Seeed Studio XIAO ESP32-S3.
3. Flash `Firmware/node_b_relay.ino` to ESP32 Classic.
4. Flash `Firmware/node_c_gateway.ino` to ESP32-S3-N16R8.

### B. Run Web App Locally
```bash
cd web
pip install -r requirements.txt
python -m uvicorn main:app --host 0.0.0.0 --port 8000
```
Open `http://localhost:8000` in Chrome or Edge.

### C. Deploy to Vercel
1. Import this repository in Vercel.
2. Set **Root Directory** to `web`.
3. Deploy — Vercel auto-detects FastAPI (`main.py` + `requirements.txt`).

---

## 9. Estimated Prototype Cost & Scalability

| Component | Est. Cost (INR) |
| :--- | :---: |
| Seeed Studio XIAO ESP32-S3 (Node A) | ₹650 |
| ESP32 Dev Module (Node B Relay) | ₹420 |
| ESP32-S3-N16R8 + 0.96" OLED (Node C Gateway) | ₹780 |
| Soil Moisture Sensor, Buzzers, Tactile Buttons, LEDs | ₹140 |
| **Total 3-Node Working Mesh** | **~₹1,990** |

**Scalability Roadmap:** Drop-in **SX1278 / SX1262 LoRa transceivers** extend single-hop range from ~300 m to **1+ km** across flooded river islands (chars/chapories) in Assam, powered by 18650 Li-ion cells + 5V solar trickle charging.

---

## 10. Author
**MD Mehtab Hussain** — Solo Developer  
Electrical Engineering, Assam Engineering College, Guwahati, Assam
