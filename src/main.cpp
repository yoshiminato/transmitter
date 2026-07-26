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

// UUID文字列に含まれる16進数1文字を、0～15の数値へ変換する。
// UUIDの形式が不正な場合を検出できるよう、変換できない文字は-1を返す。
int hexNibble(char character) {
  if (character >= '0' && character <= '9') {
    return character - '0';
  }
  if (character >= 'a' && character <= 'f') {
    return character - 'a' + 10;
  }
  if (character >= 'A' && character <= 'F') {
    return character - 'A' + 10;
  }
  return -1;
}

// "12345678-..."形式のUUIDを、iBeaconパケットへ格納する順番の
// 16バイトへ変換する。ハイフンは読み飛ばし、それ以外の文字は検証する。
bool uuidTextToIBeaconBytes(const char* uuidText, uint8_t uuidBytes[16]) {
  size_t byteIndex = 0;
  int highNibble = -1;

  for (size_t textIndex = 0; uuidText[textIndex] != '\0'; ++textIndex) {
    const char character = uuidText[textIndex];
    if (character == '-') {
      continue;
    }

    const int nibble = hexNibble(character);
    if (nibble < 0) {
      return false;
    }

    if (highNibble < 0) {
      highNibble = nibble;
      continue;
    }

    // 16バイトを超えるUUID文字列は不正として扱う。
    if (byteIndex >= 16) {
      return false;
    }
    uuidBytes[byteIndex++] =
        static_cast<uint8_t>((highNibble << 4) | nibble);
    highNibble = -1;
  }

  // 16バイトちょうどで、16進数が2文字ずつ揃っている場合だけ成功。
  return byteIndex == 16 && highNibble < 0;
}

// ESP32 BLEライブラリのBLEUUID(string)は128ビットUUIDを内部で逆順に
// 保持する一方、BLEBeacon::setProximityUUID()は内部配列をそのまま
// iBeaconパケットへコピーする。その組み合わせによるUUID反転を避けるため、
// 上で作った標準順序の16バイトを反転なしでBLEUUIDへ渡す。
bool setStandardIBeaconUuid(BLEBeacon& beacon, const char* uuidText) {
  uint8_t uuidBytes[16] = {};
  if (!uuidTextToIBeaconBytes(uuidText, uuidBytes)) {
    return false;
  }

  // 第3引数falseにより、uuidBytesを逆順へ変換せず内部配列へコピーする。
  // setProximityUUID()も同じ順番でコピーするため、電波上では
  // 12 34 56 78 ... 9a bcという標準iBeacon順序になる。
  beacon.setProximityUUID(BLEUUID(uuidBytes, sizeof(uuidBytes), false));
  return true;
}

// 実際に送信へ使用するManufacturer DataからUUID部分を取り出し、
// スマホのBLEスキャナーで見える形式へ整形する。
// 設定値だけでなく、パケット内の最終的な並びも起動ログで確認できる。
String packetUuidText(BLEBeacon& beacon) {
  const std::string data = beacon.getData();
  if (data.length() != 25) {
    return "invalid packet";
  }

  // 先頭4バイトはCompany ID、iBeacon Type、Length。
  // その直後の16バイトがProximity UUID。
  const uint8_t* uuid =
      reinterpret_cast<const uint8_t*>(data.data()) + 4;
  char formatted[37];
  snprintf(formatted, sizeof(formatted),
           "%02x%02x%02x%02x-%02x%02x-%02x%02x-"
           "%02x%02x-%02x%02x%02x%02x%02x%02x",
           uuid[0], uuid[1], uuid[2], uuid[3],
           uuid[4], uuid[5], uuid[6], uuid[7],
           uuid[8], uuid[9], uuid[10], uuid[11],
           uuid[12], uuid[13], uuid[14], uuid[15]);
  return String(formatted);
}

// 設定内容をシリアルモニターへ表示する。
// 書き込み後に、意図したUUIDや送信周期になっているか確認するための処理。
void printBeaconConfiguration(BLEBeacon& beacon) {
  Serial.println();
  Serial.println("Wallet iBeacon started");
  Serial.print("BLE MAC    : ");
  Serial.println(BLEDevice::getAddress().toString().c_str());
  Serial.print("UUID       : ");
  Serial.println(BEACON_UUID);
  Serial.print("Packet UUID: ");
  Serial.println(packetUuidText(beacon));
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
  if (!setStandardIBeaconUuid(beacon, BEACON_UUID)) {
    Serial.println("ERROR: BEACON_UUIDの形式が不正です");
    // 誤った識別情報を送信せず、設定修正を待つ。
    while (true) {
      delay(1000);
    }
  }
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

  printBeaconConfiguration(beacon);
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
