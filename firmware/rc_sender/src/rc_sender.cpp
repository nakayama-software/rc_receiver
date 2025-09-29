#include <Arduino.h>
#include <ArduinoJson.h>
#include <sbus.h>
#include <SPI.h>
#include <mcp_can.h>

// ----------------- SBUS -----------------
bfs::SbusRx sbus_rx(&Serial1);
bfs::SbusData sbus_data;

// ----------------- CAN -----------------
const int SPI_CS_PIN  = 53;
const int CAN_INT_PIN = 2;
MCP_CAN CAN(SPI_CS_PIN);

float module1_V = NAN;
float module2_V = NAN;
float battery_voltage = NAN;
float battery_percent = NAN;

const float VOLTAGE_SCALE = 4.8832 / 1000.0;
const float FULL_VOLTAGE = 29.0; // 100% = 29V

// ----------------- Timing -----------------
unsigned long lastSend = 0;
const unsigned long sendInterval = 20; // ms, ~50Hz

// ----------------- Helper -----------------
float parseVoltage(uint16_t raw) {
  if (raw == 0xFFFE || raw == 0xFFFF) return NAN;
  return raw * VOLTAGE_SCALE;
}

void processCANMessage(long unsigned int rxId, unsigned char* rxBuf) {
  switch (rxId) {
    case 0x056: // Module1電圧
      module1_V = parseVoltage((rxBuf[3] << 8) | rxBuf[2]);
      break;

    case 0x076: // Module2電圧
      module2_V = parseVoltage((rxBuf[3] << 8) | rxBuf[2]);
      break;
  }

  // Update total battery values
  if (!isnan(module1_V) && !isnan(module2_V)) {
    battery_voltage = (module1_V + module2_V)/2;
    battery_percent = (battery_voltage / FULL_VOLTAGE) * 100.0;
    if (battery_percent > 100.0) battery_percent = 100.0;
    if (battery_percent < 0.0) battery_percent = 0.0;
  } else {
    battery_voltage = NAN;
    battery_percent = NAN;
  }
}

// ----------------- Setup -----------------
void setup() {
  Serial.begin(115200);
  sbus_rx.Begin();
  Serial.println("SBUS + CAN to Jetson bridge started");

  if (CAN.begin(MCP_ANY, CAN_250KBPS, MCP_8MHZ) == CAN_OK) {
    Serial.println("CAN init OK!");
  } else {
    Serial.println("CAN init FAIL!");
    while (1);
  }
  CAN.setMode(MCP_NORMAL);
  pinMode(CAN_INT_PIN, INPUT);
}

// ----------------- Send JSON -----------------
void sendToJetson() {
  StaticJsonDocument<256> doc;

  // Add SBUS channel values
  for (int i = 0; i < 10; i++) {
    doc["ch" + String(i + 1)] = sbus_data.ch[i];
  }

  // Add failsafe/lost_frame
  doc["failsafe"] = sbus_data.failsafe;
  doc["lost_frame"] = sbus_data.lost_frame;

  // Add battery info
  doc["battery_voltage"] = isnan(battery_voltage) ? -1 : battery_voltage;
  doc["battery_percent"] = isnan(battery_percent) ? -1 : battery_percent;

  // Serialize to Serial
  serializeJson(doc, Serial);
  Serial.println();
}

// ----------------- Loop -----------------
void loop() {
  // CAN receive
  if (CAN.checkReceive() == CAN_MSGAVAIL) {
    long unsigned int rxId;
    unsigned char len;
    unsigned char rxBuf[8];

    if (CAN.readMsgBuf(&rxId, &len, rxBuf) == CAN_OK) {
      processCANMessage(rxId, rxBuf);
    }
  }

  // SBUS read
  if (sbus_rx.Read()) {
    sbus_data = sbus_rx.data();

    if (millis() - lastSend >= sendInterval) {
      lastSend = millis();
      sendToJetson();
    }
  }
}
