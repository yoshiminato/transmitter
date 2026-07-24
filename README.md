# Wallet BLE Beacon

Seeed Studio XIAO ESP32C3を財布に取り付け、iBeaconとして200 ms周期で識別情報を送信するプロジェクトです。受信側はMACアドレスではなく、UUID / Major / Minorで財布を識別します。そのため、BLEアドレスが変わっても検出できます。

## ビルドと書き込み

```bash
pio run
pio run --target upload
pio device monitor
```

ビーコンIDや送信周期は `include/beacon_config.h` で変更できます。値を変更した場合は、`beacon_receiver/include/app_config.h` の受信条件も同じ値にしてください。

## 現在の識別値

| 項目 | 値 |
|---|---|
| Device name | `Wallet-Tag` |
| UUID | `12345678-1234-1234-1234-123456789abc` |
| Major | `1`（財布） |
| Minor | `1`（タグ1号） |
| Advertising interval | 200 ms |

## 消費電力について

現在はUSB給電でのデモを優先し、連続Advertisingとしています。電池駆動へ移行する場合は、送信周期を500～1000 msへ延ばす、不要なLEDを消灯する、Deep Sleepから周期起床する、といった調整を行います。送信周期を長くすると省電力になる一方、玄関での検出に時間がかかります。
