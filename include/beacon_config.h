#pragma once

#include <stdint.h>

// ============================================================
// 財布ビーコンの識別情報
// ============================================================
// 受信側はこの3つの値を使って「自分の財布か」を判定する。
// beacon_receiver/include/app_config.h の値と必ず一致させること。
static constexpr char BEACON_DEVICE_NAME[] = "Wallet-Tag";
static constexpr char BEACON_UUID[] = "12345678-1234-1234-1234-123456789abc";
static constexpr uint16_t BEACON_MAJOR = 1;  // 持ち物の種類: 1 = 財布
static constexpr uint16_t BEACON_MINOR = 1;  // 同じ種類の中でのタグ番号

// ============================================================
// 電波強度・送信周期
// ============================================================
// 1 m離れた場所で想定するRSSI。
// 受信側で距離を推定するときの基準値としてiBeaconデータに埋め込む。
static constexpr int8_t BEACON_MEASURED_POWER = -59;

// BLEライブラリの送信周期は0.625 ms単位で指定する。
// 320 × 0.625 ms = 200 msごとに財布の存在を発信する。
// 短くすると検出は速くなるが、消費電力が増える。
static constexpr uint16_t BEACON_AD_INTERVAL_UNITS = 320;

// シリアル表示用に、設定値を分かりやすいミリ秒へ換算した値。
static constexpr uint16_t BEACON_AD_INTERVAL_MS =
    BEACON_AD_INTERVAL_UNITS * 625 / 1000;
