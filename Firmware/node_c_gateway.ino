#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// ===== VERIFIED PINS ON NODE C (ESP32-S3-N16R8) =====
#define PIN_BTN_CLEAR  41   // Button 1: Clear / Mute active SOS
#define PIN_BTN_SYNC   42   // Button 2: Re-push last SOS to Phone / Refresh OLED
#define PIN_BUZZER     2    // Active Buzzer + (NPN base signal)
#define PIN_ALERT_LED  1    // External LED (optional)
#define PIN_RGB        48   // Onboard RGB LED

#define GATEWAY_ID     200
#define RELAY_NODE_ID  102

// ===== LOCKED BLE UUIDs (MATCHES PWA app.js) =====
#define SERVICE_UUID   "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID      "beb5483e-36e1-4688-b7f5-ea07361b26a8"

uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct __attribute__((packed)) {
  uint32_t msg_id;
  uint8_t  src_node;
  uint8_t  next_hop;
  uint8_t  alert_type;
  uint8_t  is_ack;
  uint8_t  hops;
  uint8_t  ttl;
  uint8_t  water_pct;
} MeshPacket;

struct RxItem {
  MeshPacket pkt;
  int8_t rssi;
};

#define RX_BUF_SIZE 8
RxItem rxBuf[RX_BUF_SIZE];
volatile int rxHead = 0, rxTail = 0;

#define SEEN_SIZE 32
uint32_t seenIds[SEEN_SIZE] = {0};
int seenIdx = 0;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool oledOk = false;

BLECharacteristic *pChar = nullptr;
bool bleConnected = false;
bool alarmActive = false;
int totalSos = 0;
String lastJson = "";
String lastLine1 = "READY - STANDBY";
String lastLine2 = "Waiting for SOS...";
String lastLine3 = "BLE: Advertising";

void setRgb(uint8_t r, uint8_t g, uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(PIN_RGB, r, g, b);
#else
  neopixelWrite(PIN_RGB, r, g, b);
#endif
}

void buzzAlert(int count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(160);
    digitalWrite(PIN_BUZZER, LOW);
    if (i < count - 1) delay(120);
  }
}

bool initOledAuto() {
  const uint8_t pairs[][2] = {
    {5, 6}, {6, 5}, {4, 5}, {5, 4}, {4, 6}, {6, 4},
    {6, 7}, {7, 6}, {8, 9}, {9, 8}
  };
  const uint8_t addrs[] = {0x3C, 0x3D};

  for (auto &p : pairs) {
    Wire.begin(p[0], p[1]);
    Wire.setClock(100000);
    delay(15);
    for (uint8_t addr : addrs) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        if (display.begin(SSD1306_SWITCHCAPVCC, addr, true, false)) {
          Serial.printf("[GATEWAY] OLED OK on SDA=%u SCL=%u Addr=0x%02X\n", p[0], p[1], addr);
          return true;
        }
      }
    }
    Wire.end();
  }
  Serial.println("[GATEWAY] OLED not found — continuing with RGB + BLE.");
  return false;
}

bool isSeen(uint32_t id) {
  for (int i = 0; i < SEEN_SIZE; i++) if (seenIds[i] == id) return true;
  return false;
}
void markSeen(uint32_t id) {
  seenIds[seenIdx] = id;
  seenIdx = (seenIdx + 1) % SEEN_SIZE;
}

const char* alertName(uint8_t t) {
  if (t == 1) return "BOAT/TRAPPED";
  if (t == 2) return "MEDICAL SOS";
  if (t == 3) return "FLOOD WATER!";
  return "MARKED SAFE";
}

void drawOled() {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("BIPODNET GW  SOS:%d", totalSos);
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 15);
  display.println(lastLine1);
  display.setCursor(0, 29);
  display.println(lastLine2);
  display.setCursor(0, 43);
  display.println(lastLine3);

  display.setCursor(0, 55);
  display.print(bleConnected ? "BLE: PHONE LINKED" : "BLE: WAIT PHONE");
  display.display();
}

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* s) {
    bleConnected = true;
    if (!alarmActive) setRgb(0, 30, 0);
    drawOled();
    Serial.println("[GATEWAY] Phone BLE Connected!");
  }
  void onDisconnect(BLEServer* s) {
    bleConnected = false;
    if (!alarmActive) setRgb(0, 0, 25);
    drawOled();
    Serial.println("[GATEWAY] Phone BLE Disconnected — re-advertising.");
    BLEDevice::startAdvertising();
  }
};

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  int8_t rssi = (info && info->rx_ctrl) ? info->rx_ctrl->rssi : -60;
#else
void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
  int8_t rssi = -60;
#endif
  if (len != sizeof(MeshPacket)) return;
  int next = (rxHead + 1) % RX_BUF_SIZE;
  if (next != rxTail) {
    memcpy(&rxBuf[rxHead].pkt, data, sizeof(MeshPacket));
    rxBuf[rxHead].rssi = rssi;
    rxHead = next;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_CLEAR, INPUT_PULLUP);
  pinMode(PIN_BTN_SYNC, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_ALERT_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_ALERT_LED, LOW);

  oledOk = initOledAuto();
  if (oledOk) drawOled();

  WiFi.mode(WIFI_STA);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  WiFi.STA.begin();
#endif
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed!");
    return;
  }
  esp_now_register_recv_cb(onDataRecv);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST_MAC, 6);
  peer.channel = 1;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  BLEDevice::init("BIPODNET-GW");
  BLEDevice::setMTU(185);
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pChar = pService->createCharacteristic(
    CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  pChar->addDescriptor(new BLE2902());
  pChar->setValue("{\"status\":\"ready\"}");
  pService->start();

  BLEAdvertising *pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  pAdv->setScanResponse(true);
  BLEDevice::startAdvertising();

  setRgb(0, 0, 25);
  buzzAlert(1);
  Serial.println("[NODE C GATEWAY] Production firmware ready.");
}

void loop() {
  unsigned long now = millis();

  while (rxTail != rxHead) {
    RxItem item = rxBuf[rxTail];
    rxTail = (rxTail + 1) % RX_BUF_SIZE;
    MeshPacket pkt = item.pkt;

    if (pkt.is_ack != 0 || pkt.next_hop != GATEWAY_ID) continue;

    MeshPacket ack = {};
    ack.msg_id     = pkt.msg_id;
    ack.src_node   = pkt.src_node;
    ack.next_hop   = RELAY_NODE_ID;
    ack.alert_type = pkt.alert_type;
    ack.is_ack     = 1;
    ack.hops       = 1;
    ack.ttl        = 3;
    ack.water_pct  = pkt.water_pct;
    esp_now_send(BROADCAST_MAC, (uint8_t *)&ack, sizeof(ack));

    if (isSeen(pkt.msg_id)) {
      Serial.printf("[GATEWAY] Duplicate id=%lu — re-sent ACK.\n", (unsigned long)pkt.msg_id);
      continue;
    }
    markSeen(pkt.msg_id);
    totalSos++;
    uint8_t totalHops = pkt.hops + 1;

    alarmActive = true;
    digitalWrite(PIN_ALERT_LED, HIGH);
    setRgb(45, 0, 0);

    lastLine1 = String("HOUSE #") + pkt.src_node + " (" + totalHops + " HOPS)";
    lastLine2 = String(alertName(pkt.alert_type));
    lastLine3 = String("W:") + pkt.water_pct + "% RSSI:" + item.rssi + "dBm";
    drawOled();

    buzzAlert(3);

    char json[120];
    snprintf(json, sizeof(json),
             "{\"id\":%lu,\"src\":%u,\"type\":%u,\"hops\":%u,\"w\":%u,\"rssi\":%d}",
             (unsigned long)pkt.msg_id, pkt.src_node, pkt.alert_type,
             totalHops, pkt.water_pct, item.rssi);
    lastJson = String(json);
    Serial.printf("[GATEWAY] NEW SOS -> BLE: %s\n", json);

    if (pChar) {
      pChar->setValue((uint8_t*)json, strlen(json));
      if (bleConnected) pChar->notify();
    }
  }

  static unsigned long lastBtnMs = 0;
  bool b41 = (digitalRead(PIN_BTN_CLEAR) == LOW);
  bool b42 = (digitalRead(PIN_BTN_SYNC) == LOW);

  if (b41 && (now - lastBtnMs > 400)) {
    lastBtnMs = now;
    alarmActive = false;
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_ALERT_LED, LOW);
    setRgb(0, bleConnected ? 30 : 0, bleConnected ? 0 : 25);
    lastLine1 = "STANDBY (CLEARED)";
    lastLine2 = "Waiting for SOS...";
    drawOled();
    Serial.println("[GATEWAY] Btn 41: Alarm cleared.");
  } else if (b42 && (now - lastBtnMs > 400)) {
    lastBtnMs = now;
    if (bleConnected && pChar && lastJson.length() > 0) {
      pChar->setValue((uint8_t*)lastJson.c_str(), lastJson.length());
      pChar->notify();
      buzzAlert(1);
      Serial.println("[GATEWAY] Btn 42: Re-pushed last SOS to Phone.");
    } else {
      alarmActive = false;
      setRgb(0, bleConnected ? 30 : 0, bleConnected ? 0 : 25);
      drawOled();
      Serial.println("[GATEWAY] Btn 42: Refreshed display.");
    }
  }
}