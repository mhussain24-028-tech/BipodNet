#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ===== PIN MAP (SEEED STUDIO XIAO ESP32-S3) =====
#define PIN_LED_RED    D0   // GPIO 1: Sending / Waiting ACK
#define PIN_LED_GREEN  D1   // GPIO 2: ACK Confirmed
#define PIN_BTN_BOAT   D3   // GPIO 4: Boat / Trapped SOS
#define PIN_BTN_MED    D4   // GPIO 5: Medical SOS
#define PIN_BUZZER     D5   // GPIO 6: Passive Buzzer (Siren)
#define PIN_WATER_AO   D8   // GPIO 7: Soil Moisture Analog Out

// ===== MESH CONSTANTS =====
#define MY_NODE_ID     101
#define RELAY_NODE_ID  102
#define WATER_DRY_ADC  3600
#define WATER_WET_ADC  1400
#define WATER_TRIG_PCT 45

uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct __attribute__((packed)) {
  uint32_t msg_id;      // (src_node << 16) | seq
  uint8_t  src_node;    // 101 = Node A, 102 = Node B
  uint8_t  next_hop;    // 102 = Node B, 200 = Node C, 101 = Node A
  uint8_t  alert_type;  // 1=BOAT, 2=MEDICAL, 3=WATER, 4=SAFE
  uint8_t  is_ack;      // 0=SOS, 1=ACK
  uint8_t  hops;
  uint8_t  ttl;
  uint8_t  water_pct;
} MeshPacket;

uint16_t seqNum = 1;
bool awaitingAck = false;
MeshPacket pendingPkt;
unsigned long lastRetryMs = 0;
unsigned long lastWaterTrigMs = 0;
unsigned long lastBtnMs = 0;
unsigned long lastBlinkMs = 0;
bool redState = false;

volatile bool gotAckFlag = false;
volatile uint32_t ackMsgId = 0;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
#else
void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len != sizeof(MeshPacket)) return;
  MeshPacket pkt;
  memcpy(&pkt, data, sizeof(MeshPacket));
  if (pkt.is_ack == 1 && pkt.next_hop == MY_NODE_ID && pkt.src_node == MY_NODE_ID) {
    ackMsgId = pkt.msg_id;
    gotAckFlag = true;
  }
}

void playSiren(int cycles, int lowHz, int highHz, int stepDelayMs) {
  for (int c = 0; c < cycles; c++) {
    for (int f = lowHz; f <= highHz; f += 60) {
      tone(PIN_BUZZER, f);
      delay(stepDelayMs);
    }
    for (int f = highHz; f >= lowHz; f -= 60) {
      tone(PIN_BUZZER, f);
      delay(stepDelayMs);
    }
  }
  noTone(PIN_BUZZER);
}

void chirpBoot() {
  tone(PIN_BUZZER, 1800);
  delay(90);
  noTone(PIN_BUZZER);
}

void chirpSend() {
  playSiren(2, 1100, 2600, 8);
}

void chirpWaterSiren() {
  playSiren(3, 1400, 3000, 6);
}

void chirpAckOk() {
  tone(PIN_BUZZER, 2200);
  delay(100);
  noTone(PIN_BUZZER);
  delay(70);
  tone(PIN_BUZZER, 3000);
  delay(180);
  noTone(PIN_BUZZER);
}

uint8_t readWaterPct() {
  int raw = analogRead(PIN_WATER_AO);
  int pct = map(raw, WATER_DRY_ADC, WATER_WET_ADC, 0, 100);
  return (uint8_t)constrain(pct, 0, 100);
}

void triggerSOS(uint8_t alertType, uint8_t waterPct) {
  pendingPkt.msg_id     = ((uint32_t)MY_NODE_ID << 16) | seqNum++;
  pendingPkt.src_node   = MY_NODE_ID;
  pendingPkt.next_hop   = RELAY_NODE_ID;
  pendingPkt.alert_type = alertType;
  pendingPkt.is_ack     = 0;
  pendingPkt.hops       = 0;
  pendingPkt.ttl        = 3;
  pendingPkt.water_pct  = waterPct;

  awaitingAck = true;
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_RED, HIGH);

  esp_now_send(BROADCAST_MAC, (uint8_t *)&pendingPkt, sizeof(pendingPkt));
  lastRetryMs = millis();

  Serial.printf("[NODE A] Sent SOS id=%lu type=%u water=%u%%\n",
                (unsigned long)pendingPkt.msg_id, alertType, waterPct);

  if (alertType == 3) chirpWaterSiren();
  else chirpSend();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BTN_BOAT, INPUT_PULLUP);
  pinMode(PIN_BTN_MED, INPUT_PULLUP);
  analogReadResolution(12);

  digitalWrite(PIN_LED_RED, LOW);
  digitalWrite(PIN_LED_GREEN, LOW);
  noTone(PIN_BUZZER);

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

  chirpBoot();
  Serial.println("[NODE A #101] Ready.");
}

void loop() {
  unsigned long now = millis();

  if (gotAckFlag) {
    gotAckFlag = false;
    if (awaitingAck && ackMsgId == pendingPkt.msg_id) {
      awaitingAck = false;
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_GREEN, HIGH);
      chirpAckOk();
      Serial.printf("[NODE A] ACK CONFIRMED for id=%lu!\n", (unsigned long)ackMsgId);
    }
  }

  if (now - lastBtnMs > 400) {
    if (digitalRead(PIN_BTN_BOAT) == LOW) {
      lastBtnMs = now;
      triggerSOS(1, readWaterPct());
    } else if (digitalRead(PIN_BTN_MED) == LOW) {
      lastBtnMs = now;
      triggerSOS(2, readWaterPct());
    }
  }

  static unsigned long lastWaterLog = 0;
  uint8_t wpct = readWaterPct();
  if (now - lastWaterLog > 2000) {
    lastWaterLog = now;
    Serial.printf("[NODE A] Water ADC=%d (%u%%)\n", analogRead(PIN_WATER_AO), wpct);
  }
  if (wpct >= WATER_TRIG_PCT && (now - lastWaterTrigMs > 15000)) {
    lastWaterTrigMs = now;
    triggerSOS(3, wpct);
  }

  if (awaitingAck) {
    if (now - lastBlinkMs > 250) {
      lastBlinkMs = now;
      redState = !redState;
      digitalWrite(PIN_LED_RED, redState);
    }
    if (now - lastRetryMs > 3500 + random(50, 300)) {
      lastRetryMs = now;
      esp_now_send(BROADCAST_MAC, (uint8_t *)&pendingPkt, sizeof(pendingPkt));
      Serial.printf("[NODE A] Retrying SOS id=%lu...\n", (unsigned long)pendingPkt.msg_id);
    }
  }
}