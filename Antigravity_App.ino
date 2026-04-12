/*
 * ============================================
 * ESP32 Robot Controller — BLE Version
 * ============================================
 * 
 * This replaces the Classic Bluetooth Serial code
 * with BLE (Bluetooth Low Energy) so it works with
 * the web-based controller app in Chrome on Android.
 * 
 * WHAT CHANGED:
 *   - Communication uses BLE UART service
 *   - Servos move smoothly using a non-blocking timer
 *   - Motors use simple digitalWrite for maximum torque
 * 
 * WIRING (Updated):
 *   - Servo 1: Pin 5
 *   - Servo 2: Pin 18
 *   - Servo 3: Pin 19
 *   - Servo 4: Pin 21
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
// =====================
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// =====================
// MOTOR PINS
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
// NON-BLOCKING SERVO SPEED TRACKERS
// =====================
int currentServoPos[4] = {90, 0, 0, 0};
int targetServoPos[4]  = {90, 0, 0, 0};
unsigned long lastServoTime = 0;
const int SERVO_INTERVAL = 15; // Lower number = faster, Higher = slower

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
    delay(10);
  }
  Serial.println(msg);
}

// =====================
// BLE DATA RECEIVED CALLBACK
// =====================
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    std::string rxValue = pCharacteristic->getValue();
    if (rxValue.length() < 1) return;

    char cmd = rxValue[0];
    Serial.print("Received: ");
    Serial.println(cmd);

    // MOTOR CONTROL (Simple High-Torque)
    if (cmd == 'F') { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); sendToPhone("Moving Forward"); }
    else if (cmd == 'B') { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); sendToPhone("Moving Backward"); }
    else if (cmd == 'L') { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); sendToPhone("Turning Left"); }
    else if (cmd == 'R') { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); sendToPhone("Turning Right"); }
    else if (cmd == 'S') { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); sendToPhone("Stopped"); }

    // SERVO CONTROL
    else if (cmd >= '1' && cmd <= '4') {
      int angle = 0;
      if (rxValue.length() > 1) {
        String angleStr = "";
        for (size_t i = 1; i < rxValue.length(); i++) {
          char c = rxValue[i];
          if (c >= '0' && c <= '9') angleStr += c;
        }
        angle = angleStr.toInt();
      }

      switch (cmd) {
        case '1': 
          angle = constrain(angle, 0, 180);
          targetServoPos[0] = angle; 
          break;
        case '2': angle = constrain(angle, 0, 50);  targetServoPos[1] = angle; break;
        case '3': angle = constrain(angle, 0, 50);  targetServoPos[2] = angle; break;
        case '4': angle = constrain(angle, 0, 120); targetServoPos[3] = angle; break;
      }
      Serial.printf("Servo %c set target: %d\n", cmd, angle);
      sendToPhone("Servo " + String(cmd) + " -> " + String(angle));
    }

    // HOME POSITION
    else if (cmd == 'H') {
      targetServoPos[0] = 90;
      targetServoPos[1] = 0;
      targetServoPos[2] = 0;
      targetServoPos[3] = 0;
      sendToPhone("Home Position");
    }
  }
};

// =====================
// SETUP
// =====================
void setup() {
  Serial.begin(115200);

  // MOTOR SETUP (No PWM, simple ON/OFF for full power)
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  // We use 500-2400 range for M1 to hit physical limits exactly at 180 slider
  s1.attach(5, 500, 2400); 
  s2.attach(18);
  s3.attach(19);
  s4.attach(21);

  // Initial Relaxed Position
  s1.write(90); delay(100);
  s2.write(0);  delay(100);
  s3.write(0);  delay(100);
  s4.write(0);  delay(100);

  // BLE SETUP
  BLEDevice::init("ESP32_ROBOT");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);
  pTxCharacteristic->addDescriptor(new BLE2902());
  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  pRxCharacteristic->setCallbacks(new MyCallbacks());
  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0);
  BLEDevice::startAdvertising();

  Serial.println("Robot Ready (Simple Motor Drive + Slow Servos)");
}

// =====================
// LOOP
// =====================
void loop() {
  // Non-blocking smooth servo step logic
  if (millis() - lastServoTime >= SERVO_INTERVAL) {
    lastServoTime = millis();
    if (currentServoPos[0] != targetServoPos[0]) { currentServoPos[0] += (targetServoPos[0] > currentServoPos[0]) ? 1 : -1; s1.write(currentServoPos[0]); }
    if (currentServoPos[1] != targetServoPos[1]) { currentServoPos[1] += (targetServoPos[1] > currentServoPos[1]) ? 1 : -1; s2.write(currentServoPos[1]); }
    if (currentServoPos[2] != targetServoPos[2]) { currentServoPos[2] += (targetServoPos[2] > currentServoPos[2]) ? 1 : -1; s3.write(currentServoPos[2]); }
    if (currentServoPos[3] != targetServoPos[3]) { currentServoPos[3] += (targetServoPos[3] > currentServoPos[3]) ? 1 : -1; s4.write(currentServoPos[3]); }
  }

  // Handle reconnection
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    pServer->startAdvertising();
    Serial.println("Restarted advertising...");
    oldDeviceConnected = deviceConnected;
  }
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }
}
