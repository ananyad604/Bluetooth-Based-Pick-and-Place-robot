/*
 * ============================================
 * ESP32 Robot Controller — BLE Version
 * ============================================
 * 
 * This replaces the Classic Bluetooth Serial code
 * with BLE (Bluetooth Low Energy) so it works with
 * the web-based controller app in Chrome on Android.
 * 
 * WHAT CHANGED from your original code:
 *   - Removed: BluetoothSerial.h
 *   - Added:   BLEDevice, BLEServer, BLEUtils, BLE2902
 *   - Communication now uses BLE UART service
 *   - ALL motor/servo logic is EXACTLY the same
 * 
 * WIRING: No changes needed — same pins as before.
 * 
 * LIBRARIES NEEDED:
 *   - ESP32 Board Package (you already have this)
 *   - ESP32Servo library (you already have this)
 *   - BLE libraries come built-in with ESP32 board package
 * 
 * ============================================
 */

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ESP32Servo.h>

// =====================
// BLE UART SERVICE UUIDs
// (Standard Nordic UART — must match the web app)
// =====================
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"  // Web app writes here
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"  // ESP32 sends notifications here

// =====================
// MOTOR PINS (same as your original code)
// =====================
#define ENA 32
#define IN1 33
#define IN2 25
#define IN3 26
#define IN4 27
#define ENB 14

// =====================
// SERVO OBJECTS
// =====================
Servo s1, s2, s3, s4;

// =====================
// BLE OBJECTS
// =====================
BLEServer *pServer = NULL;
BLECharacteristic *pTxCharacteristic;
bool deviceConnected = false;
bool oldDeviceConnected = false;

// =====================
// BLE CONNECTION CALLBACKS
// =====================
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println(">> Phone connected!");
  }

  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println(">> Phone disconnected!");
  }
};

// =====================
// SEND FEEDBACK TO PHONE
// =====================
void sendToPhone(String msg) {
  if (deviceConnected && pTxCharacteristic) {
    pTxCharacteristic->setValue(msg.c_str());
    pTxCharacteristic->notify();
    delay(10);  // small delay for BLE stack
  }
  Serial.println(msg);
}

// =====================
// BLE DATA RECEIVED CALLBACK
// This runs whenever the phone sends a command
// =====================
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    std::string rxValue = pCharacteristic->getValue();

    if (rxValue.length() < 1) return;

    char cmd = rxValue[0];
    Serial.print("Received: ");
    Serial.println(cmd);

    // =====================
    // MOTOR CONTROL
    // (Exactly the same logic as your original code)
    // =====================

    if (cmd == 'F') {         // Forward
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW);
      digitalWrite(IN4, HIGH);
      sendToPhone("Moving Forward");
    }

    else if (cmd == 'B') {    // Backward
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
      digitalWrite(IN3, HIGH);
      digitalWrite(IN4, LOW);
      sendToPhone("Moving Backward");
    }

    else if (cmd == 'L') {    // Left
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, HIGH);
      digitalWrite(IN3, LOW);
      digitalWrite(IN4, HIGH);
      sendToPhone("Turning Left");
    }

    else if (cmd == 'R') {    // Right
      digitalWrite(IN1, HIGH);
      digitalWrite(IN2, LOW);
      digitalWrite(IN3, HIGH);
      digitalWrite(IN4, LOW);
      sendToPhone("Turning Right");
    }

    else if (cmd == 'S') {    // Stop
      digitalWrite(IN1, LOW);
      digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW);
      digitalWrite(IN4, LOW);
      sendToPhone("Stopped");
    }

    // =====================
    // SERVO CONTROL
    // Command format: "1 90" or "2 45" etc.
    // First char = servo number, rest = angle
    // =====================

    else if (cmd >= '1' && cmd <= '4') {
      int angle = 0;
      if (rxValue.length() > 1) {
        // Parse the angle from the rest of the string (skip space if present)
        String angleStr = "";
        for (size_t i = 1; i < rxValue.length(); i++) {
          char c = rxValue[i];
          if (c >= '0' && c <= '9') {
            angleStr += c;
          }
        }
        angle = angleStr.toInt();
      }

      switch (cmd) {
        case '1':
          angle = constrain(angle, 0, 180);
          s1.write(angle);
          sendToPhone("Base -> " + String(angle) + "°");
          break;
        case '2':
          angle = constrain(angle, 0, 50);
          s2.write(angle);
          sendToPhone("Shoulder -> " + String(angle) + "°");
          break;
        case '3':
          angle = constrain(angle, 0, 50);
          s3.write(angle);
          sendToPhone("Elbow -> " + String(angle) + "°");
          break;
        case '4':
          angle = constrain(angle, 0, 120);
          s4.write(angle);
          sendToPhone("Gripper -> " + String(angle) + "°");
          break;
      }
    }

    // =====================
    // HOME POSITION
    // =====================
    else if (cmd == 'H') {
      s1.write(90);
      delay(200);
      s2.write(0);
      delay(200);
      s3.write(0);
      delay(200);
      s4.write(0);
      sendToPhone("Home Position");
    }
  }
};

// =====================
// SETUP
// =====================
void setup() {
  Serial.begin(115200);

  // =====================
  // MOTOR SETUP (same as your original code)
  // =====================
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  // =====================
  // SERVO SETUP (same as your original code)
  // =====================
  s1.attach(17);
  s2.attach(5);
  s3.attach(18);
  s4.attach(19);

  // Initial positions
  s1.write(90);
  delay(200);
  s2.write(0);
  delay(200);
  s3.write(0);
  delay(200);
  s4.write(0);
  delay(200);

  // =====================
  // BLE SETUP
  // =====================
  // Step 1: Create BLE device with name "ESP32_ROBOT"
  BLEDevice::init("ESP32_ROBOT");

  // Step 2: Create BLE server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Step 3: Create UART service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Step 4: Create TX characteristic (ESP32 → Phone, notifications)
  pTxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_TX,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());

  // Step 5: Create RX characteristic (Phone → ESP32, write)
  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_RX,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  // Step 6: Start service & advertising
  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0);
  BLEDevice::startAdvertising();

  Serial.println("=========================");
  Serial.println("  ESP32 Robot Ready!");
  Serial.println("  BLE Name: ESP32_ROBOT");
  Serial.println("  Waiting for connection...");
  Serial.println("=========================");
}

// =====================
// LOOP
// =====================
void loop() {
  // Handle disconnection — restart advertising so phone can reconnect
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    pServer->startAdvertising();
    Serial.println("Restarted advertising...");
    oldDeviceConnected = deviceConnected;
  }

  // Handle new connection
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }
}
