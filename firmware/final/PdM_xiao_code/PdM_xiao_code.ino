//   28:05:A5:66:E7:0C

#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_wifi.h>

#define TMP117_ADDR 0x48
#define TEMP_REG    0x00

uint8_t broadcastAddress[] = {0x28, 0x05, 0xA5, 0x66, 0xE7, 0x0C}; 

typedef struct struct_message {
    int id;          
    float value;     
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

unsigned long windowStart = 0;
const unsigned long windowDuration = 5000;
float tempSum = 0.0;
unsigned long sampleCount = 0;

void sendOnAllChannels() {
    int channels[] = {1, 6, 11, 13}; 
    for (int i = 0; i < 4; i++) {
        esp_wifi_set_channel(channels[i], WIFI_SECOND_CHAN_NONE);
        esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
        delay(20);
    }
}

int16_t readTempRaw() {
  Wire.beginTransmission(TMP117_ADDR);
  Wire.write(TEMP_REG);
  Wire.endTransmission(false);
  Wire.requestFrom(TMP117_ADDR, 2);
  uint8_t msb = Wire.read();   // read MSB first, then LSB (fixed order)
  uint8_t lsb = Wire.read();
  return (int16_t)((msb << 8) | lsb);
}

void setup() {
    Serial.begin(115200);
    Wire.begin(6, 7);      
    Wire.setClock(100000);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); 

    if (esp_now_init() != ESP_OK) return;

    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;  
    peerInfo.encrypt = false;
    esp_now_add_peer(&peerInfo);

    myData.id = 2; // ID for Temperature
    windowStart = millis();
}

void loop() {
    int16_t rawTemp = readTempRaw();
    float temperature = rawTemp * 0.0078125;

    tempSum += temperature;
    sampleCount++;

    if (millis() - windowStart >= windowDuration) {
        myData.value = tempSum / sampleCount; 

        Serial.print("Broadcasting TEMP: "); Serial.println(myData.value, 2);

        sendOnAllChannels();

        tempSum = 0.0;
        sampleCount = 0;
        windowStart = millis();
    }
    delay(250); 
}