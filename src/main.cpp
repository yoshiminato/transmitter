#include <Arduino.h>
#include <BLEAdvertising.h>
#include <BLEBeacon.h>
#include <BLEDevice.h>
#include <BLEUtils.h>

#include "beacon_config.h"

namespace {

unsigned long lastHeartbeatMs = 0;

void printBeaconConfiguration() {
  Serial.println();
  Serial.println("Wallet iBeacon started");
  Serial.print("BLE MAC    : ");
  Serial.println(BLEDevice::getAddress().toString().c_str());
  Serial.print("UUID       : ");
  Serial.println(BEACON_UUID);
  Serial.print("Major      : ");
  Serial.println(BEACON_MAJOR);
  Serial.print("Minor      : ");
  Serial.println(BEACON_MINOR);
  Serial.print("Interval   : ");
  Serial.print(BEACON_AD_INTERVAL_MS);
  Serial.println(" ms");
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1500);

  BLEDevice::init(BEACON_DEVICE_NAME);
  BLEDevice::createServer();

  BLEBeacon beacon;
  // iBeacon manufacturer ID is stored little-endian by the ESP32 BLE library.
  beacon.setManufacturerId(0x4C00);
  beacon.setProximityUUID(BLEUUID(BEACON_UUID));
  beacon.setMajor(BEACON_MAJOR);
  beacon.setMinor(BEACON_MINOR);
  beacon.setSignalPower(BEACON_MEASURED_POWER);

  BLEAdvertisementData advertisementData;
  advertisementData.setFlags(0x06);
  advertisementData.setManufacturerData(beacon.getData());

  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->setAdvertisementData(advertisementData);
  advertising->setScanResponse(false);
  advertising->setMinInterval(BEACON_AD_INTERVAL_UNITS);
  advertising->setMaxInterval(BEACON_AD_INTERVAL_UNITS);
  advertising->start();

  printBeaconConfiguration();
}

void loop() {
  const unsigned long now = millis();
  if (now - lastHeartbeatMs >= 60000UL) {
    lastHeartbeatMs = now;
    Serial.println("Wallet iBeacon: advertising");
  }

  delay(100);
}
