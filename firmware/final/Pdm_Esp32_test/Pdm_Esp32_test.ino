void setup() {
  Serial.begin(115200);                 // USB debug
  Serial2.begin(115200, SERIAL_8N1, 16, 17); // RX=16, TX=17

  delay(1000);
  Serial2.println("Hello from ESP32");
}

void loop() {
  // nothing
}
