#include <Wire.h>
#include <NimBLEDevice.h>
#include "MAX30105.h"

const int PIN_ECG = 34;
const int PIN_LEAD_MINUS = 35;
const int PIN_LEAD_PLUS = 32;
const int PIN_BUZZER = 25;
const int PIN_SDA = 21;
const int PIN_SCL = 22;

#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define DATA_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define COMMAND_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a9"

const uint32_t ECG_INTERVAL_US = 4000;
const int ECG_PER_PACKET = 10;
const int MAX_PPG_PER_PKT = 8;
const int ECG_LEADS_OFF_VAL = 2048;
const uint32_t LEAD_ALARM_GAP_MS = 2500;

MAX30105 ppgSensor;
NimBLECharacteristic *dataChar;

bool ppgReady = false;
volatile bool bleConnected = false;
volatile bool streamEnabled = true;

int16_t ecgBuffer[ECG_PER_PACKET];
uint8_t ecgCount = 0;
uint32_t irBuffer[MAX_PPG_PER_PKT];
uint32_t redBuffer[MAX_PPG_PER_PKT];
uint8_t ppgCount = 0;

uint32_t packetStartTime = 0;
uint32_t lastSampleTime = 0;
uint32_t lastLeadAlarm = 0;

void beep(uint32_t durationMs) {
  tone(PIN_BUZZER, 2700, durationMs);
}

void resetBuffers() {
  ecgCount = 0;
  ppgCount = 0;
}

void readPPG() {
  ppgSensor.check();
  while (ppgSensor.available()) {
    bool canStore = bleConnected && streamEnabled && ppgCount < MAX_PPG_PER_PKT;
    if (canStore) {
      redBuffer[ppgCount] = ppgSensor.getFIFORed();
      irBuffer[ppgCount] = ppgSensor.getFIFOIR();
      ppgCount++;
    }
    ppgSensor.nextSample();
  }
}

bool startPPG() {
  if (!ppgSensor.begin(Wire, I2C_SPEED_STANDARD)) return false;
  byte ledBrightness = 0x3F;
  byte sampleAverage = 1;
  byte ledMode = 2;
  int sampleRate = 100;
  int pulseWidth = 411;
  int adcRange = 4096;
  ppgSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
  return true;
}

struct ServerCallbacks : NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo&) override {
    resetBuffers();
    bleConnected = true;
    streamEnabled = true;
    beep(120);
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    bleConnected = false;
    NimBLEDevice::startAdvertising();
  }
};

struct CommandCallbacks : NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo&) override {
    String command = characteristic->getValue().c_str();
    command.trim();
    command.toUpperCase();
    if (command.length() == 0) return;
    if (command == "START") {
      resetBuffers();
      streamEnabled = true;
      beep(350);
    } else if (command == "STOP") {
      streamEnabled = false;
      beep(350);
    } else if (command == "BEEP") {
      beep(450);
    } else {
      beep(250);
    }
  }
};

void setupBLE() {
  NimBLEDevice::init("CardioPTT");
  NimBLEDevice::setMTU(247);
  NimBLEDevice::setPower(9);
  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  NimBLEService *service = server->createService(SERVICE_UUID);
  dataChar = service->createCharacteristic(DATA_UUID, NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic *cmdChar = service->createCharacteristic(
      COMMAND_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  cmdChar->setCallbacks(new CommandCallbacks());
  service->start();
  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
  advertising->enableScanResponse(true);
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setName("CardioPTT");
  advertising->start();
}

void sendPacket(bool leadPlusOff, bool leadMinusOff) {
  uint8_t packet[91] = {};
  uint8_t ppgInPacket = ppgCount;
  memcpy(packet, &packetStartTime, 4);
  packet[4] = leadPlusOff | (leadMinusOff << 1) | 4;
  packet[5] = ECG_PER_PACKET;
  packet[6] = ppgInPacket;
  memcpy(packet + 7, ecgBuffer, ECG_PER_PACKET * 2);
  memcpy(packet + 27, irBuffer, ppgInPacket * 4);
  memcpy(packet + 27 + ppgInPacket * 4, redBuffer, ppgInPacket * 4);
  size_t totalSize = 27 + ppgInPacket * 8;
  dataChar->setValue(packet, totalSize);
  dataChar->notify();
  resetBuffers();
}

void setup() {
  pinMode(PIN_LEAD_PLUS, INPUT);
  pinMode(PIN_LEAD_MINUS, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_ECG, ADC_11db);
  Wire.begin(PIN_SDA, PIN_SCL);
  ppgReady = startPPG();
  setupBLE();
  beep(100);
  lastSampleTime = micros();
}

void loop() {
  if (ppgReady) readPPG();

  uint32_t now = micros();
  if (now - lastSampleTime < ECG_INTERVAL_US) return;
  if (now - lastSampleTime > 10 * ECG_INTERVAL_US) {
    lastSampleTime = now;
  } else {
    lastSampleTime += ECG_INTERVAL_US;
  }

  bool leadPlusOff = digitalRead(PIN_LEAD_PLUS);
  bool leadMinusOff = digitalRead(PIN_LEAD_MINUS);
  bool anyLeadOff = leadPlusOff || leadMinusOff;

  if (anyLeadOff && millis() - lastLeadAlarm > LEAD_ALARM_GAP_MS) {
    lastLeadAlarm = millis();
    beep(120);
  }

  if (!bleConnected || !streamEnabled) return;

  if (ecgCount == 0) packetStartTime = now;
  ecgBuffer[ecgCount] = anyLeadOff ? ECG_LEADS_OFF_VAL : analogRead(PIN_ECG);
  ecgCount++;

  if (ecgCount >= ECG_PER_PACKET) {
    sendPacket(leadPlusOff, leadMinusOff);
  }
}
