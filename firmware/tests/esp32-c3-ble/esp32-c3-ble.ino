#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

/// @brief Prints values written by a connected BLE GATT client.
class MyCallbacks : public BLECharacteristicCallbacks {
 public:
  /// @brief Handles one client write to the test characteristic.
  ///
  /// @param characteristic Characteristic whose owned value was updated.
  void onWrite(BLECharacteristic* characteristic) override {
    const std::string value = characteristic->getValue();

    if (!value.empty()) {
      Serial.println("*********");
      Serial.print("New value: ");

      for (char character : value) {
        Serial.print(character);
      }

      Serial.println();
      Serial.println("*********");
    }
  }
};

/// @brief Creates a writable BLE characteristic and begins advertising it.
void setup() {
  Serial.begin(115200);

  BLEDevice::init("MyESP32");
  BLEServer* server = BLEDevice::createServer();
  BLEService* service = server->createService(SERVICE_UUID);
  BLECharacteristic* characteristic = service->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);

  // The BLE server owns this callback for the lifetime of the characteristic;
  // this one-time allocation is intentionally outside the steady-state loop.
  characteristic->setCallbacks(new MyCallbacks());
  characteristic->setValue("Hello World");
  service->start();
  server->getAdvertising()->start();
}

/// @brief Leaves all asynchronous BLE work to the framework task.
void loop() {
  delay(2000);
}
