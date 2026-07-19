#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEBeacon.h>
#include <BLEAdvertising.h>

#define BEACON_UUID "12345678-1234-1234-1234-123456789ABC"
#define BEACON_MAJOR 1
#define BEACON_MINOR 1

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("iBeacon starting...");

  BLEDevice::init("XIAO-iBeacon");

  // BLEのMACアドレスを表示
  BLEAddress bleAddress = BLEDevice::getAddress();

  Serial.print("BLE MAC Address: ");
  Serial.println(bleAddress.toString().c_str());

  BLEDevice::createServer();

  BLEBeacon beacon;
  beacon.setManufacturerId(0x4C00);
  beacon.setProximityUUID(BLEUUID(BEACON_UUID));
  beacon.setMajor(htons(BEACON_MAJOR));
  beacon.setMinor(htons(BEACON_MINOR));
  beacon.setSignalPower(-59);

  BLEAdvertisementData advertisementData;
  advertisementData.setFlags(0x06);
  advertisementData.setManufacturerData(beacon.getData());

  BLEAdvertising *advertising = BLEDevice::getAdvertising();

  advertising->setAdvertisementData(advertisementData);
  advertising->setScanResponse(false);
  advertising->setMinInterval(160);
  advertising->setMaxInterval(160);

  BLEDevice::startAdvertising();

  Serial.println("iBeacon advertising started");
  Serial.print("Device name : ");
  Serial.println("XIAO-iBeacon");
  Serial.print("UUID        : ");
  Serial.println(BEACON_UUID);
  Serial.print("Major       : ");
  Serial.println(BEACON_MAJOR);
  Serial.print("Minor       : ");
  Serial.println(BEACON_MINOR);
}

void loop() {
  delay(1000);
}