#include <Arduino.h>
#include <BLEAdvertising.h>
#include <BLEBeacon.h>
#include <BLEDevice.h>
#include <BLEUtils.h>

#include "beacon_config.h"

namespace {

// 最後に「送信中」とシリアル出力した時刻。
// millis()はESP32起動後の経過時間をミリ秒で返す。
unsigned long lastHeartbeatMs = 0;

// 設定内容をシリアルモニターへ表示する。
// 書き込み後に、意図したUUIDや送信周期になっているか確認するための処理。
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
  // シリアルモニターを115200 bpsで開始する。
  // USB接続直後のログ欠落を避けるため、少し待ってからBLEを初期化する。
  Serial.begin(115200);
  delay(1500);

  // BLE機能を初期化する。
  // createServer()はAdvertisingを開始するためのBLEスタックを準備する処理。
  // 今回は接続通信をせず、ビーコン情報を一方向に送信する。
  BLEDevice::init(BEACON_DEVICE_NAME);
  BLEDevice::createServer();

  // ==========================================================
  // iBeaconとして送信するデータを作る
  // ==========================================================
  BLEBeacon beacon;

  // 0x004CはAppleのManufacturer ID。
  // ESP32 BLEライブラリの内部エンディアンに合わせて0x4C00を指定する。
  beacon.setManufacturerId(0x4C00);

  // UUIDでこのシステム、Majorで持ち物の種類、Minorで個体を識別する。
  // MACアドレスではなくこれらを使うことで、BLEアドレスが変化しても
  // 同じ財布タグとして受信側が認識できる。
  beacon.setProximityUUID(BLEUUID(BEACON_UUID));
  beacon.setMajor(BEACON_MAJOR);
  beacon.setMinor(BEACON_MINOR);

  // 1 m地点での想定RSSIを送信データへ含める。
  beacon.setSignalPower(BEACON_MEASURED_POWER);

  // ==========================================================
  // BLE Advertisingパケットを組み立てる
  // ==========================================================
  BLEAdvertisementData advertisementData;

  // 0x06は「一般検出可能」「BR/EDR非対応」を表すBLEの標準フラグ。
  advertisementData.setFlags(0x06);

  // 作成したiBeaconデータをManufacturer Specific Dataとして格納する。
  advertisementData.setManufacturerData(beacon.getData());

  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->setAdvertisementData(advertisementData);

  // iBeacon情報だけで識別できるため、追加のScan Responseは送らない。
  advertising->setScanResponse(false);

  // 最小・最大を同じ値にして、一定の200 ms周期で送信する。
  advertising->setMinInterval(BEACON_AD_INTERVAL_UNITS);
  advertising->setMaxInterval(BEACON_AD_INTERVAL_UNITS);

  // ここから財布ビーコンの送信が継続する。
  advertising->start();

  printBeaconConfiguration();
}

void loop() {
  const unsigned long now = millis();

  // BLE Advertising自体はESP32のBLE機能がバックグラウンドで継続する。
  // loop()では60秒ごとに生存ログを出し、停止していないことを確認する。
  if (now - lastHeartbeatMs >= 60000UL) {
    lastHeartbeatMs = now;
    Serial.println("Wallet iBeacon: advertising");
  }

  // CPUを占有し続けないよう短時間待機する。
  delay(100);
}
