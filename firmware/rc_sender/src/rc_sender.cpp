#include <Arduino.h>
#include <ArduinoJson.h>
#include <sbus.h> 

// SBUS receiver on Serial1 (RX1)
bfs::SbusRx sbus_rx(&Serial1);
bfs::SbusData sbus_data;

// Timing
unsigned long lastSend = 0;
const unsigned long sendInterval = 20; // ms, ~50Hz

void setup() {
  Serial.begin(115200);   
  sbus_rx.Begin();      
  Serial.println("SBUS to Jetson bridge started");
}

void sendToJetson() {
  // Create JSON document
  StaticJsonDocument<256> doc;

  // Add channel values
  for (int i = 0; i < 10; i++) {  
    doc["ch" + String(i + 1)] = sbus_data.ch[i];
  }

  // Add failsafe and lost_frame flags
  doc["failsafe"] = sbus_data.failsafe;
  doc["lost_frame"] = sbus_data.lost_frame;

  // Directly serialize to Serial
  serializeJson(doc, Serial);
  Serial.println(); // add newline for easy parsing on Jetson
}

void loop() {
  // Continuously read SBUS frames
  if (sbus_rx.Read()) {
    sbus_data = sbus_rx.data();

    // Send at limited rate
    if (millis() - lastSend >= sendInterval) {
      lastSend = millis();
      sendToJetson();
    }
  }
}
