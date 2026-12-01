#include <WiFi.h>
#include <esp_now.h>
#include <TFT_eSPI.h>
#include "esp_wifi.h"

TFT_eSPI tft = TFT_eSPI();

/* ---------- Data ---------- */
typedef struct {
  uint8_t node_id;
  float temperature;
} SensorPacket;

float temps[3] = {0, 0, 0};
bool received[3] = {false, false, false};

/* ---------- ESP-NOW RX (OLD API, core 2.x) ---------- */
void onReceive(const uint8_t *mac, const uint8_t *data, int len) {
  if (len != sizeof(SensorPacket)) return;

  SensorPacket pkt;
  memcpy(&pkt, data, sizeof(pkt));

  if (pkt.node_id >= 1 && pkt.node_id <= 3) {
    temps[pkt.node_id - 1] = pkt.temperature;
    received[pkt.node_id - 1] = true;
  }
}

void setup() {
  delay(1500);                    // let power stabilize
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17); // UART to STM32

  /* Wi-Fi + ESP-NOW */
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    while (1);
  }
  esp_now_register_recv_cb(onReceive);

  /* TFT */
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextSize(2);

  tft.println("ESP32 Gateway");
  tft.println("waiting data...");
}

void loop() {

  /* when all 3 sensors reported */
  if (received[0] && received[1] && received[2]) {

    char out[64];
    snprintf(out, sizeof(out),
             "T1:%.1f,T2:%.1f,T3:%.1f\n",
             temps[0], temps[1], temps[2]);

    Serial2.print(out);

    received[0] = received[1] = received[2] = false;
  }

  /* receive mean from STM32 */
  if (Serial2.available()) {
    String resp = Serial2.readStringUntil('\n');

    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.println("Mean Temp:");
    tft.println(resp);
  }
}
