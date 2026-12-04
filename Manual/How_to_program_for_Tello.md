# MicJack で Tello をプログラミングする方法

MicJack には Ryze Tech / DJI **Tello** ドローンを IchigoJam BASIC から Wi-Fi 経由で簡単に操縦できる専用コマンド（`TJ` / `FP` コマンド）が搭載されています。

> [!NOTE]
> `TJ`（Tello Join/Command）と `FP`（Flight Plan）のどちらのプレフィックスでも同じように利用できます。コマンドの送信・応答の詳細は [MJRefer.md](MJRefer.md) もあわせてご覧ください。

---

## 事前準備（Tello への接続）

1. Tello の電源を入れます。
2. IchigoJam で MicJack との通信速度を合わせます（`micjack_m5` や多くの構成では `BPS 115200`）。
3. Tello の Wi-Fi アクセスポイント（例: `TELLO-XXXXXX`）へ接続します。

```basic
?"MJ APC TELLO-XXXXXX
```

接続できたら、`TJ` コマンドを送信できる状態になります。

---

## プログラム例

### 例1：キュー（Queue）を使った自動飛行プログラム

コマンドを一旦キュー（待ち行列）に溜めてから、`TJ QGO` で順番に自動実行する例です。

```basic
10 ?"TJ RESOFF
20 ?"TJ TAKEOFF
30 ?"TJ UP 50
40 ?"TJ CW 90
50 ?"TJ FORWARD 100
60 ?"TJ LAND
70 ?"TJ QGO
```

- `TJ QCLR`: 溜まったキューをクリアします。
- `TJ QGO`: キューに溜めたコマンドを順番に実行します。

### 例2：ダイレクトコマンド（1つずつ順次実行）

応答（`OK` 等）を確認しながら直接 Tello にコマンドを送る例です。

```basic
10 ?"TJ RESON
20 ?"TJ COMMAND
30 WAIT 120
40 ?"TJ TAKEOFF
50 WAIT 300
60 ?"TJ FORWARD 50
70 WAIT 240
80 ?"TJ LAND
```

---

## Tello コマンド一覧（`TJ` / `FP`）

### 1. 接続・制御・応答管理

| コマンド | 説明 |
|---|---|
| `TJ COMMAND` | Tello を SDK モード（コマンド受付状態）にする |
| `TJ CLOSE` | Tello との UDP 通信ソケットを閉じる |
| `TJ RESON` | Tello からの応答（`ok` / `error` 等）を IchigoJam へ返す（デフォルト ON） |
| `TJ RESOFF` | Tello からの応答を IchigoJam へ返さない |
| `TJ STATE` | Tello の現在状態（高度・バッテリー・温度等、ポート 8890）を受信して表示 |

### 2. キュー制御（連続飛行コマンド予約）

| コマンド | 説明 |
|---|---|
| `TJ QCLR` | キューに溜まっているコマンドをすべて消去する |
| `TJ QGO` | キューに溜まったコマンドを先頭から順番に実行する |

### 3. 飛行・アクションコマンド

| コマンド | パラメータ範囲 | 説明 |
|---|---|---|
| `TJ TAKEOFF` | — | 自動離陸 |
| `TJ LAND` | — | 自動着陸 |
| `TJ EMERGENCY` | — | モーター緊急停止 |
| `TJ STREAMON` | — | ビデオストリーム ON |
| `TJ STREAMOFF` | — | ビデオストリーム OFF |
| `TJ UP <x>` | `20` 〜 `500` (cm) | 上昇 |
| `TJ DOWN <x>` | `20` 〜 `500` (cm) | 下降 |
| `TJ LEFT <x>` | `20` 〜 `500` (cm) | 左へ移動 |
| `TJ RIGHT <x>` | `20` 〜 `500` (cm) | 右へ移動 |
| `TJ FORWARD <x>` | `20` 〜 `500` (cm) | 前進 |
| `TJ BACK <x>` | `20` 〜 `500` (cm) | 後退 |
| `TJ CW <x>` | `1` 〜 `360` (度) | 時計回りに回転 |
| `TJ CCW <x>` | `1` 〜 `360` (度) | 反時計回りに回転 |
| `TJ FLIP <d>` | `l` / `r` / `f` / `b` | フリップ（左・右・前・後） |
| `TJ GO <x> <y> <z> <speed>` | `x,y,z`: `-500`〜`500`, `speed`: `10`〜`100` | 指定座標へ移動 |
| `TJ CURVE <x1> <y1> <z1> <x2> <y2> <z2> <speed>` | `x,y,z`: `-500`〜`500`, `speed`: `10`〜`60` | 円弧を描いて移動 |
| `TJ STOP` | — | ホバリング停止 |

### 4. 設定コマンド

| コマンド | パラメータ | 説明 |
|---|---|---|
| `TJ SPEED <x>` | `10` 〜 `100` (cm/s) | 飛行速度を設定 |
| `TJ RC <a> <b> <c> <d>` | `-100` 〜 `100` | 4ch RC 操作（左右/前後/上下/ヨー） |
| `TJ WIFI <ssid> <pass>` | SSID とパスワード | Tello の Wi-Fi SSID とパスワードを変更 |
| `TJ MON` | — | ミッションパッド検出 ON |
| `TJ MOFF` | — | ミッションパッド検出 OFF |
| `TJ MDIRECTION <x>` | `0` / `1` / `2` | ミッションパッド検出方向（下/前/両方） |
| `TJ AP <ssid> <pass>` | SSID とパスワード | Tello をステーションモードで指定 AP へ接続（Tello EDU） |

### 5. ステータス取得コマンド（`TJ S ...`）

| コマンド | 説明 |
|---|---|
| `TJ S SPEED` | 現在の設定速度を取得 |
| `TJ S BATTERY` | バッテリー残量（%）を取得 |
| `TJ S TIME` | 飛行時間を取得 |
| `TJ S WIFI` | Wi-Fi SNR（信号品質）を取得 |
| `TJ S SDK` | Tello SDK バージョンを取得 |
| `TJ S SN` | シリアル番号を取得 |
| `TJ S HEIGHT` | 現在の高度を取得 |
| `TJ S TEMP` | 機体温度を取得 |
| `TJ S ATTITUDE` | 姿勢（pitch / roll / yaw）を取得 |
| `TJ S BARO` | 気圧計値を取得 |
| `TJ S ACCELERATION` | 加速度（x / y / z）を取得 |
| `TJ S TOF` | ToF センサー距離を取得 |

---

- [MicJack マニュアル (Manual)](Manual.md)
- [MicJack コマンドリファレンス (MJRefer)](MJRefer.md)
- [Kidspod.club の使い方](How_to_use_kidspod.md)
