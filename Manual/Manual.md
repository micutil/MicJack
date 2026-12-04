# MicJack マニュアル（Manual）

**MicJack** は、こどもパソコン **IchigoJam** 用の Wi-Fi アダプターソフトウェア（ファームウェア）です。
[MixJuice](http://mixjuice.shizentai.jp/) 互換のコマンド体系をベースに、HTTPS 通信・NTP 時刻取得・SPIFFS / SD 保存・Web キーボード・BLE キーボード・CardKB・Ryze Tello ドローン制御などの機能を搭載しています。

**v1.4.0** からは、従来の ESP8266 / ESP32 単体（`MicJack.ino`）に加え、M5Stack シリーズ全 15 機種および汎用 ESP32 / ESP32-C3 / ESP32-S3 に対応した **`micjack_m5`** と、ブラウザから直接書き込める **Web インストーラー** を提供しています。

---

## 1. 注意事項（重要：3.3V 専用）

> [!CAUTION]
> **GPIO・UART・I2C 接続はすべて 3.3V 専用（5V 入力厳禁）です。**
> ESP8266 / ESP32 / ESP32-C3 / ESP32-S3 のピンには 5V トレラント（耐圧）がありません。IchigoJam の `TXD` / `RXD` などの **3.3V 系信号** を使用してください。5V 信号を直接入力すると IC が破損します。

- M5Stack 系の Grove 端子（Port A / Port C 等）は、赤線（VCC）が **5V**、白・黄線（信号線）が **3.3V** です。IchigoJam と接続する際は **`TX` / `RX` / `GND` の 3 本のみ** を接続してください（電源の 5V を IchigoJam の 3.3V 系ピンへ繋がないよう注意してください）。

---

## 2. クイックスタート（`micjack_m5` / Web インストーラー）

PC（Google Chrome または Microsoft Edge）と USB ケーブルがあれば、Arduino IDE の環境構築なしでそのまま書き込めます。

1. **[MicJack Web Installer](https://micutil.github.io/MicJack/)** を Chrome / Edge で開きます。
2. お使いの機種を選択し、USB ケーブルで接続して **「INSTALL」** をクリックします。
3. IchigoJam 本体と以下のように配線します（クロス接続）。
   - IchigoJam `TXD` ↔ M5 / ESP32 の `RX`
   - IchigoJam `RXD` ↔ M5 / ESP32 の `TX`
   - IchigoJam `GND` ↔ M5 / ESP32 の `GND`
4. IchigoJam の電源を入れ、通信速度を **115200 bps** に設定します。
   ```basic
   BPS 115200
   ```
5. 動作確認（バージョン表示）：
   ```basic
   ?"MJ VER
   ```

> [!TIP]
> 電源投入直後に IchigoJam で `?"MJ VER` が表示できない場合は、IchigoJam 側で `BPS 115200` を実行しているか、TX と RX がクロス接続になっているかを確認してください。

---

## 3. 対応機種とピン配置（`micjack_m5`）

### M5Stack シリーズ（Web インストーラー対応 15 機種）

| 機種名 | UART `TX` / `RX` | I2C `SDA` / `SCL` | `KBD1` (CLK) / `KBD2` (DATA) | `LED` 入力 → 出力 | 画面・ボタン (`BtnA`) |
|---|---|---|---|---|---|
| **M5Stack Core** | `G17` / `G16` | `G21` / `G22` | `G21` / `G22` *(共用)* | `G35` → `G2` + 画面 | 2.0" LCD / GPIO 39 |
| **M5Stack Core2** | `G14` / `G13` | `G32` / `G33` | `G32` / `G33` *(共用)* | `G35` → 画面仮想 LED | 2.0" LCD / タッチ BtnA |
| **M5Stack CoreS3** | `G17` / `G18` | `G2` / `G1` | `G2` / `G1` *(共用)* | `G8` → 画面仮想 LED | 2.0" LCD / タッチ BtnA |
| **M5StickC Plus** | `G0` / `G26` | `G32` / `G33` | `G33` / `G32` *(共用)* | `G36` → `G10` + 画面 | 1.14" LCD / GPIO 37 |
| **M5StickC Plus2** | `G0` / `G26` | `G32` / `G33` | `G33` / `G32` *(共用)* | `G36` → 画面仮想 LED | 1.14" LCD / GPIO 37 |
| **M5StickS3** | `G43` / `G44` | `G9` / `G10` | `G9` / `G10` *(共用)* | `G7` → 画面仮想 LED | 1.14" IPS / GPIO 11 |
| **M5Atom Lite / Matrix** | `G22` / `G19` | `G26` / `G32` | `G21` / `G25` | `G33` → `G27` (RGB) | RGB LED / GPIO 39 |
| **M5Atom Echo** | `G21` / `G25` | `G26` / `G32` | `G26` / `G32` *(共用)* | — → `G27` (RGB) | RGB LED / GPIO 39 |
| **M5AtomS3** | `G6` / `G5` | `G2` / `G1` | `G7` / `G8` | `G38` → 画面仮想 LED | 0.85" LCD / GPIO 41 |
| **M5Stamp C3 (初代)** | `G21` / `G20` | `G8` / `G10` | `G4` / `G5` | `G6` → `G2` (RGB) | RGB LED / GPIO 3 |
| **M5Stamp C3U** | `G21` / `G20` | `G8` / `G10` | `G4` / `G5` | `G6` → `G2` (RGB) | RGB LED / GPIO 9 |
| **M5Stamp S3 / S3A** | `G43` / `G44` | `G13` / `G15` | `G7` / `G9` | `G5` → `G21` (RGB) | RGB LED / GPIO 0 |
| **M5Stamp Pico** | `G22` / `G21` | `G32` / `G33` | `G18` / `G19` | `G25` → `G27` (RGB) | RGB LED / GPIO 39 |
| **M5Cardputer (V1.0/1.1)** | `G43` / `G44` | `G2` / `G1` | `G2` / `G1` *(共用)* | — → 画面仮想 LED | 1.14" LCD / 内蔵 KB |
| **M5Cardputer-Adv** | `G43` / `G44` | `G2` / `G1` | `G1` / `G2` *(共用)* | `G13` → 画面仮想 LED | 1.14" LCD / 内蔵 KB |

### 汎用 ESP32 ボード（ソースビルド対応：`src/board_config.h`）

| ターゲット (`-D` フラグ) | UART `TX` / `RX` | I2C `SDA` / `SCL` | `KBD1` / `KBD2` | `LED` 入力 → 出力 | ボタン |
|---|---|---|---|---|---|
| **Generic ESP32** (`IJ_BOARD_GENERIC_ESP32`) | `G17` / `G16` | `G21` / `G22` | `G21` / `G22` | `G15` → `G2` | `G0` |
| **Generic ESP32-C3** (`IJ_BOARD_GENERIC_ESP32C3`) | `G21` / `G20` | `G4` / `G5` | `G4` / `G5` | `G6` → `G8` | `G9` |
| **Generic ESP32-S3** (`IJ_BOARD_GENERIC_ESP32S3`) | `G17` / `G18` | `G8` / `G9` | `G8` / `G9` | `G10` → `G48` (RGB) | `G0` |

> [!NOTE]
> `micjack_m5` で画面付きモデルを使う場合、液晶には現在のモード・Wi-Fi SSID・IP アドレス・`http://micjack.local/`・BLE キーボード接続状態などが表示されます。`?"MJ ROT <角度>`（0 / 90 / 180 / 270）で画面の向きを回転できます。

---

## 4. Wi-Fi の接続方法

### 周辺のアクセスポイントを検索する

```basic
?"MJ APL
```

検出されたアクセスポイントのリスト（番号・SSID・暗号化方式・電波強度）が表示されます。

### 指定した Wi-Fi ルーターへ接続する（Station モード）

```basic
?"MJ APC your-ssid your-password
```

- **SSID やパスワードに半角スペースが含まれる場合**:
  半角スペースの前にバックスラッシュ（`\`）を付けて `\ ` と記述してください（MixJuice 1.4.1 互換仕様）。バックスラッシュ自体を表す場合は `\\` と書きます。
  例：`?"MJ APC My\ Home\ WiFi pass\ 1234`
- 接続情報は不揮発領域に保存され、次回起動時から自動的に再接続されます。
- 接続状態の簡易確認には `?"MJ APS`（または MixJuice 1.4.1 互換の `?"MJ APS S` で 1 行ステータス取得）が使えます。

### 接続情報をリセット・切り替える

複数の Wi-Fi 設定を切り替える登録コマンドも利用できます：
- `?"MJ RGA <ssid> <pass>`：接続先プロファイルを登録（`RGC` で接続、`RGL` で一覧、`RGD` で削除）
- `?"MJ APD"`：現在の Wi-Fi 接続を切断

### SoftAP モード（MicJack 自身がアクセスポイントになる）

屋外やルーターがない環境でスマホ・PC から直接 MicJack に接続したい場合に使います。

```basic
?"MJ SOFTAP MicJackAP 12345678
```

（または画面付きモデルでは `BtnA` の長押しで自動的に SoftAP + Web サーバーが起動します。）

---

## 5. キーボードの使い方（3 通りの入力方法）

`micjack_m5` は、IchigoJam 本体の PS/2 キーボードの代わりに、以下の 3 通りのキーボード入力を UART 経由で IchigoJam へ送信できます。

### 方法 A：BLE キーボード（Bluetooth Low Energy）

ESP32 / ESP32-C3 / ESP32-S3 内蔵の Bluetooth（NimBLE）で市販の BLE キーボードを直接ペアリングできます。

1. BLE キーボード側をペアリング待機モードにします。
2. IchigoJam から周辺デバイスをスキャンします。
   ```basic
   ?"BJ SCAN
   ```
   （従来の `?"MJ BTS` でも同様に動作します。）
3. 見つかった番号（例: `0`）を指定して接続します。
   ```basic
   ?"BJ CONN 0
   ```
4. **自動再接続**：一度接続した BLE キーボードのアドレスは自動保存され、次回電源投入時も近くにあれば自動で再接続します。
5. **配列の切り替え（JIS / US）**：
   BLE HID プロトコルではキーボードの物理配列を自動判別できないため、記号がずれる場合は手動で切り替えます（設定は保存されます）。
   ```basic
   ?"BJ JIS
   ```
   または US 配列に戻す場合：
   ```basic
   ?"BJ US
   ```
6. その他のコマンド：`BJ STAT`（状態確認）、`BJ DISC`（切断）、`BJ FORGET`（ペアリング情報消去）。

### 方法 B：CardKB（I2C ミニキーボード）

M5Stack 製の **CardKB（Unit CardKB / I2C アドレス `0x5F`）** を各機種の Grove / I2C 端子（`SDA` / `SCL`）に接続すると、特別なコマンドなしで自動的に認識され、そのままキー入力が IchigoJam に送られます。

### 方法 C：Web キーボード（PC / スマホブラウザ + QR コード）

スマホや PC のブラウザを IchigoJam のキーボードとして使えます。

1. **Web サーバーを起動する**：
   - コマンドで起動：`?"MJ SVR`
   - 画面付きモデルで起動：**`BtnA` を約 1.5 秒長押し** します。Wi-Fi 未接続時（または AP モード時）は SoftAP を立ち上げ、**2 段階の QR コード**（1 つ目：Wi-Fi 接続用 QR、2 つ目：Web キーボード URL 用 QR）を順番に表示します。
2. **ブラウザで開く**：
   同じネットワークに接続した PC / スマホから以下の URL にアクセスします（mDNS 対応環境ならホスト名でそのまま開けます）。
   - **`http://micjack.local/`** （または画面に表示された IP アドレス `http://192.168.x.x/`）
3. **キーボード入力を使う**：
   - **PC / Mac**: ページを開いた状態でキーボードをタイプすると、リアルタイムで IchigoJam へキー入力が送信されます。コマンド送信欄から 1 行まとめて送信することも可能です。
   - **スマートフォン**: 画面内の **「IchigoJam KB」** ボタン（`/ijkbl.html`）を押すと、IchigoJam 専用の仮想キーボード配列（`ESC`・カーソルキー・ファンクションキー・カタカナ/記号等）が表示されます。

> [!NOTE]
> `micjack_m5` は外付けの IchigoJam と UART（115200bps）で接続するアダプターであるため、IchigoJam 本体の VRAM 全画面ドットイメージをブラウザにリアルタイムミラーリングする機能はありません（シリアル経由のキー送信・コマンド送受信に対応しています）。

---

## 6. 従来の MicJack（ESP8266 / Arduino IDE 版）について

初代 ESP8266 版（ESP-WROOM-02 等）や `MicJack/MicJack.ino` を Arduino IDE からビルドして使う場合の手順概要です。

### 従来の主なピン接続（ESP8266 / ESP-WROOM-02）

| 機能 | ESP8266 ピン | 備考 |
|---|---|---|
| `UART TX` / `RX` | `TXD0` / `RXD0` | IchigoJam の `RXD` / `TXD` と接続 |
| ステータス LED | `IO2` / `IO16` 等 | モデルにより異なる |
| KBD1 / KBD2 (PS/2 キーボード風入力) | `IO4`, `IO5` 等 | Web キーボードからのダイレクトキー送信用（構成による） |

### Arduino IDE でのビルドと SPIFFS アップロード（ESP8266）

1. Arduino IDE のボードマネージャで **ESP8266**（esp8266 by ESP8266 Community）をインストールします。
2. ボードに `Generic ESP8266 Module` 等を選択し、Flash Size で SPIFFS 容量（例: `4M (1M SPIFFS)` または `4M (2M SPIFFS)`）を割り当てます。
3. スケッチ `MicJack.ino` を書き込みます。
4. Web キーボード用の HTML / 画像ファイル（`data/` フォルダ内の `ijkbl.html`, `ijkbll.html`, `ijkbs.html`, `ijkbsl.html` 等）を **ESP8266 Sketch Data Upload** ツールで SPIFFS へアップロードします。

> [!TIP]
> 従来の ESPWriter バイナリアプリ（`Install/` / `Installer/`）は配布を終了し、M5Stack / ESP32 シリーズ向けにはブラウザだけで完結する **[Web インストーラー](https://micutil.github.io/MicJack/)** に移行しました。

---

## 7. 応用機能（関連ドキュメント）

- **[MicJack コマンドリファレンス (MJRefer.md)](MJRefer.md)**: 全 `MJ` / `TJ` / `FP` / `BJ` コマンドの詳細仕様
- **[Tello プログラミングガイド (How_to_program_for_Tello.md)](How_to_program_for_Tello.md)**: Ryze Tello ドローンの操縦方法
- **[Kidspod.club の使い方 (How_to_use_kidspod.md)](How_to_use_kidspod.md)**: プログラムのクラウド保存・読み込み

---

## 8. バージョン履歴

- **v1.4.0**: `micjack_m5` 追加（M5Stack 系 15 機種＋汎用 ESP32/C3/S3 対応）、Web インストーラー公開、MixJuice 1.4.1 新コマンド対応（`MJ APS S`, `MJ TCP`, `MJ SLEEP`, `MJ APC` の `\ ` スペースエスケープ）、BLE キーボード（`BJ` コマンド・JIS/US 切替・自動再接続）、CardKB 自動認識、`BtnA` 長押し SoftAP + 2 段階 QR コード、`http://micjack.local/` mDNS 対応、`MJ ROT` 画面回転。
- **v1.3.0b1**: SD カード対応強化、Tello 拡張コマンド、複数アクセスポイント登録（`RGA/RGC/RGL/RGD`）。
- **v1.2.x**: ESP32 / M5Stack / M5StickC 対応、`TJ`/`FP` Tello コマンド追加、HTTPS (`GETS` / `POSTS`)・NTP 対応。
- **v0.2.0 〜 v1.1.x**: ESP8266 ベース版リリース、MixJuice 互換 HTTP / UDP、Web 仮想キーボード (`/ijkb*`)、kidspod.club 対応 (`PKP` / `GKP`)。
