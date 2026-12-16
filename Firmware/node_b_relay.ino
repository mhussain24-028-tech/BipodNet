#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ===== PIN MAP (ESP32 CLASSIC) =====
#define PIN_LED_STATUS 2    // Onboard Blue LED (blinks while queue has unsent SOS)
#define PIN_BTN_SOS    0    // Onboard BOOT button (or external Medical SOS button)

#define MY_NODE_ID     102
#define NODE_A_ID      101
#define GATEWAY_ID     200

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

// Incoming ISR ring buffer
#define RX_BUF_SIZE 8
MeshPacket rxBuf[RX_BUF_SIZE];
volatile int rxHead = 0, rxTail = 0;

// Store-and-Forward retry queue (survives Gateway outage until ACK returns)
#define QUEUE_SIZE 10
struct QueueSlot {
  bool active;
  MeshPacket pkt;
  unsigned long lastSentMs;
};
QueueSlot sfQueue[QUEUE_SIZE];

// Recently ACKed packet IDs (for duplicate suppression)
#define ACKED_SIZE 24
uint32_t ackedIds[ACKED_SIZE] = {0};
int ackedIdx = 0;

uint16_t localSeq = 1;
unsigned long lastBtnMs = 0;
unsigned long lastBlinkMs = 0;
bool ledState = false;

bool wasAcked(uint32_t id) {
  for (int i = 0; i < ACKED_SIZE; i++) if (ackedIds[i] == id) return true;
  return false;
}
void markAcked(uint32_t id) {
  ackedIds[ackedIdx] = id;
  ackedIdx = (ackedIdx + 1) % ACKED_SIZE;
}

bool enqueueForGateway(const MeshPacket &pkt) {
  for (int i = 0; i < QUEUE_SIZE; i++) {
    if (sfQueue[i].active && sfQueue[i].pkt.msg_id == pkt.msg_id) {
      return false; // Already queued
    }
  }
  for (int i = 0; i < QUEUE_SIZE; i++) {
    if (!sfQueue[i].active) {
      sfQueue[i].active = true;
      sfQueue[i].pkt = pkt;
      sfQueue[i].lastSentMs = 0; // Send immediately
      return true;
    }
  }
  // Overwrite oldest slot if full
  sfQueue[0].active = true;
  sfQueue[0].pkt = pkt;
  sfQueue[0].lastSentMs = 0;
  return true;
}

void removeFromQueue(uint32_t msgId) {
  for (int i = 0; i < QUEUE_SIZE; i++) {
    if (sfQueue[i].active && sfQueue[i].pkt.msg_id == msgId) {
      sfQueue[i].active = false;
    }
  }
}

int countPending() {
  int c = 0;
  for (int i = 0; i < QUEUE_SIZE; i++) if (sfQueue[i].active) c++;
  return c;
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
#else
void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len != sizeof(MeshPacket)) return;
  int next = (rxHead + 1) % RX_BUF_SIZE;
  if (next != rxTail) {
    memcpy(&rxBuf[rxHead], data, sizeof(MeshPacket));
    rxHead = next;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_STATUS, OUTPUT);
  pinMode(PIN_BTN_SOS, INPUT_PULLUP);
  digitalWrite(PIN_LED_STATUS, LOW);

  for (int i = 0; i < QUEUE_SIZE; i++) sfQueue[i].active = false;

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

  Serial.println("[NODE B #102 RELAY] Store-and-Forward Ready.");
}

void loop() {
  unsigned long now = millis();

  // 1. Process incoming ESP-NOW packets
  while (rxTail != rxHead) {
    MeshPacket pkt = rxBuf[rxTail];
    rxTail = (rxTail + 1) % RX_BUF_SIZE;

    if (pkt.next_hop != MY_NODE_ID) continue;

    // A) Incoming SOS from Node A -> queue for Node C
    if (pkt.is_ack == 0 && pkt.ttl > 0) {
      if (wasAcked(pkt.msg_id)) {
        // Re-send ACK to Node A if it missed the first ACK
        if (pkt.src_node == NODE_A_ID) {
          MeshPacket ack = pkt;
          ack.is_ack = 1;
          ack.next_hop = NODE_A_ID;
          esp_now_send(BROADCAST_MAC, (uint8_t *)&ack, sizeof(ack));
        }
        continue;
      }

      pkt.next_hop = GATEWAY_ID;
      pkt.hops++;
      pkt.ttl--;
      if (enqueueForGateway(pkt)) {
        Serial.printf("[RELAY] Stored SOS id=%lu from #%u -> forwarding to GW\n",
                      (unsigned long)pkt.msg_id, pkt.src_node);
      }
    }
    // B) Incoming ACK from Node C -> clear queue & forward back to Node A
    else if (pkt.is_ack == 1) {
      removeFromQueue(pkt.msg_id);
      markAcked(pkt.msg_id);
      Serial.printf("[RELAY] Got ACK from GW for id=%lu (src=#%u)\n",
                    (unsigned long)pkt.msg_id, pkt.src_node);

      if (pkt.src_node == NODE_A_ID) {
        pkt.next_hop = NODE_A_ID;
        pkt.hops++;
        esp_now_send(BROADCAST_MAC, (uint8_t *)&pkt, sizeof(pkt));
        delay(40);
        esp_now_send(BROADCAST_MAC, (uint8_t *)&pkt, sizeof(pkt));
        Serial.printf("[RELAY] Forwarded ACK back to Node A (#101).\n");
      }
    }
  }

  // 2. Local House #102 Medical SOS button (active LOW)
  if (digitalRead(PIN_BTN_SOS) == LOW && (now - lastBtnMs > 500)) {
    lastBtnMs = now;
    MeshPacket localPkt = {};
    localPkt.msg_id     = ((uint32_t)MY_NODE_ID << 16) | localSeq++;
    localPkt.src_node   = MY_NODE_ID;
    localPkt.next_hop   = GATEWAY_ID;
    localPkt.alert_type = 2; // Medical SOS
    localPkt.is_ack     = 0;
    localPkt.hops       = 0;
    localPkt.ttl        = 3;
    localPkt.water_pct  = 0;
    enqueueForGateway(localPkt);
    Serial.printf("[RELAY #102] Local Medical SOS queued id=%lu\n",
                  (unsigned long)localPkt.msg_id);
  }

  // 3. Store-and-Forward retry loop (retries every 2.5s until GW ACKs)
  for (int i = 0; i < QUEUE_SIZE; i++) {
    if (sfQueue[i].active && (sfQueue[i].lastSentMs == 0 || (now - sfQueue[i].lastSentMs > 2500))) {
      sfQueue[i].lastSentMs = now;
      esp_now_send(BROADCAST_MAC, (uint8_t *)&sfQueue[i].pkt, sizeof(MeshPacket));
      Serial.printf("[RELAY] Pushing id=%lu to GW (pending=%d)\n",
                    (unsigned long)sfQueue[i].pkt.msg_id, countPending());
    }
  }

  // 4. Status LED: fast blink while holding unsent SOS, solid OFF when clear
  if (countPending() > 0) {
    if (now - lastBlinkMs > 200) {
      lastBlinkMs = now;
      ledState = !ledState;
      digitalWrite(PIN_LED_STATUS, ledState);
    }
  } else {
    digitalWrite(PIN_LED_STATUS, LOW);
  }
}