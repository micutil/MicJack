<p align="center">
  <img src="image/micjack-logo-v8/lockup-horizontal/micjack-lockup-1024.png" alt="MicJack" width="520" />
</p>

# MicJack (マイク・ジャック) 

**MIT License** ([LICENSE](LICENSE)) — Copyright (c) Michio Ono (Micono Utilities)

![](image/M5StickC01.jpg)

**MicJack** は、IchigoJamとつないで、インターネットにつなげて使えるMixJuice互換のESP-WROOM-02（以降、ESP8266）用のプログラムです。またESP-WROOM-32（以降、ESP32）や、M5Stack 全15機種（ESP32 / ESP32-C3 / ESP32-S3）にも対応しました。ESP8266を搭載したモジュールの他、M5Stack Core / Core2 / CoreS3 / StickC Plus / Plus2 / StickS3 / Atom / AtomS3 / Stamp / Cardputer などに入れて使うことができます。またMicJackは、トイドローンのTelloの操作を行うためのコマンドにも対応しています。

[イチゴジャムシピさんのサイトでMicJackに関しての紹介して頂いております。](https://15jamrecipe.jimdofree.com/mixjuice/micjack/)


#### MicJackの特徴
- MixJuice v1.4.1 とほぼ互換の機能（`MJ APS S` / `MJ TCP` / `MJ SLEEP` / 空白エスケープ対応）
- 簡単なWebサーバー機能（`http://micjack.local/` mDNS 対応・Web インストーラ対応）
- **Web ターミナル（`/term.html`）& カナ/キャラ対応 Web キーボード（`/keyboard.html`）**
  - [tomos2027/ichigojam-term-esp32](https://github.com/tomos2027/ichigojam-term-esp32) の「ブラウザから ESP32 経由で IchigoJam を操作する」コンセプトを着想元としつつ、ソースコードは一切流用せず、**HTTP ポーリング（ポート 80：`/term/poll`・`/term/send`）**、**スマホ向け開閉式キーパッド（`英数`・`ｶﾀｶﾅ`・`ｷｬﾗ/絵文字`）**、**`Edit:ON` / `Direct` 切替・`IJAirTerm` 互換 UI** という異なった独自実装で対応しています。
- Web画面経由での仮想キーボード（本体ボタン 1.5 秒長押しで SoftAP＋QR コード表示・Mac/PC ダイレクトキー入力対応）
- BLE キーボード接続（`BJ SCAN` / `BJ CONN` / `BJ JIS` / `BJ US`、起動時自動再接続）
- Kidspod; に対応したコマンド
- Kidspod; にIchigonQuestのプログラムの受送信
- Tello 操作コマンド
- ESP32系にも対応：ESP32系モジュール版、M5Stack 全15機種（`micjack_m5`）
- ESP32系でIchigoJamのLED信号の入力に対応
- M5Stack / M5StickC / M5Atom / 全機種で、CardKBユニット（`0x5F` 自動認識）やFACESを使った文字入力
- SPIFFSやSDにIchigoJamのプログラムを保存できます

**詳しい説明書は [Manual/Manual.md](Manual/Manual.md)（[HTML版](https://micutil.github.io/MicJack/manuals/Manual.html)）や [Manual/MJRefer.md](Manual/MJRefer.md)（[HTML版](https://micutil.github.io/MicJack/manuals/MJRefer.html)）をご覧ください。**

### マニュアル・ドキュメント一覧
- **[MicJack マニュアル (Manual)](Manual/Manual.md)** / [HTML版](https://micutil.github.io/MicJack/manuals/Manual.html)
- **[MicJack コマンドリファレンス (MJRefer)](Manual/MJRefer.md)** / [HTML版](https://micutil.github.io/MicJack/manuals/MJRefer.html)
- **[Tello プログラミングガイド](Manual/How_to_program_for_Tello.md)** / [HTML版](https://micutil.github.io/MicJack/manuals/How_to_program_for_Tello.html)
- **[Kidspod.club の使い方](Manual/How_to_use_kidspod.md)** / [HTML版](https://micutil.github.io/MicJack/manuals/How_to_use_kidspod.html)
- **[Web インストーラー (Chrome / Edge)](https://micutil.github.io/MicJack/)**

### ディレクトリ構成

| フォルダ / ファイル | 内容 |
| :--- | :--- |
| [micjack_m5/](micjack_m5/) | **v1.4.0** ファームウェアソース（M5Stack 全 15 機種＋汎用 ESP32 系、`KBD1/2`・LED 連動対応） |
| [docs/](docs/) | **Web インストーラー**（`index.html`、各機種マージ済み `.bin`、マニフェスト、HTML マニュアル） |
| [Manual/](Manual/) | マニュアル 4 種（`Manual` / `MJRefer` / `Tello` / `Kidspod` の `.md`・`.html`） |
| [MicJack/](MicJack/) | 従来版（ESP8266 / ESP32 用 `MicJack.ino` スケッチ一式） |
| [bin/](bin/) | 従来版（ESP8266 / ESP32）用ビルド済みバイナリ |
| [firmwares/](firmwares/) | 従来版 IJUtilities 用プリセット |
| [image/](image/) | ドキュメント表示用の画像ファイル |


<img src="image/ESP32.jpg" height="200">  <img src="image/M5Stack.jpg" height ="200"> <img src="image/m5atom.jpg" height="200"> **M5Atom**<br/>
<img src="image/M5StickC.jpg" height ="120"> **M5StickC** <img src="image/m5stickcplus.jpg" height ="180"> **M5StickC plus**<br/>
#### Web UI（トップページ / Web ターミナル / Web キーボード）
<table>
  <tr>
    <td align="center"><img src="image/MicJacktop.png" width="240" alt="MicJack トップページ" /><br/><b>トップページ (<code>/</code>)</b></td>
    <td align="center"><img src="image/MicJackWebTerm.png" width="240" alt="MicJack Web ターミナル" /><br/><b>Web ターミナル (<code>/term.html</code>)</b></td>
    <td align="center"><img src="image/MicJackWebKB.png" width="240" alt="MicJack Web キーボード" /><br/><b>Web キーボード (<code>/keyboard.html</code>)</b></td>
  </tr>
</table>
**文字の入力は、スマホの Web ターミナル・Web キーボードや、[M5StackのCardKB](https://www.switch-science.com/catalog/5689/)、または [M5CardKB for MJ](https://github.com/micutil/M5CardKB_for_MJ) で入力することもできます**<br/>
<br/>

#### [TELLOについて]
200g以下の軽量トーイドローンの [**TELLO (RYYZE社)** ](https://www.ryzerobotics.com/jp/tello) を操作コマンドに対応しています。また、IchigoJamでTELLO / TELLO EDUをコントロールできるようにした [FruitPonch (フルーツポンチ)](https://na-s.jp/FruitPunch/) の省略操作コマンドにも似せてあります。以下のようなIchigoJamを利用してTelloを操作しているページがありますので参考にして下さい。

- [TELLO EDU x IchigoJam - プログラミングでeスポーツ大会＠鯖江](https://fukuno.jig.jp/2471)
- [ How to fly a drone with programming by IchigoJam! / IchigoDakeでドローン “Tello” をプログラミングする方法！]()
- [ IchigoJam + Tello フライト マニュアル (IchigoJam BASIC編)](https://na-s.jp/FruitPunch/docs/manual_1.1.0_ja.html)


**[更新内容]**

v1.4.1 (2026/12/29)

- (新規) **Web ターミナル（`/term.html`）** および **カナ/キャラ対応 Web キーボード（`/keyboard.html`）** を追加（`data/` SPIFFS 配信）。
  - [tomos2027/ichigojam-term-esp32](https://github.com/tomos2027/ichigojam-term-esp32) をコンセプトの着想元に、**HTTP ポーリング（ポート 80：`/term/poll`・`/term/send`）**・**スマホ向け開閉式キーパッド（`英数`・`ｶﾀｶﾅ`・`ｷｬﾗ/絵文字`）**・**`Edit:ON` / `Direct` 切替・`IJAirTerm` 互換 UI** として完全新規実装。
- (新規) **汎用 `MJ` 拡張コマンド** を追加：`MJ GSP`（GitHub サンプル取得）、`MJ APCHEX`、`MJ VER`、`MJ RESET`、`MJ NTP`、`MJ SVR` / `MJ SVR STOP`、`MJ SDWRITE` / `MJ SDREAD`（＋`MJ SD*` エイリアス）、`MJ I2C`（I2C スキャン）。
- (改善) トップページ（`data/index.html`）をモダン UI に刷新し、`WiFi.setSleep(false)`・CardKB 未接続時の I2C スキップ・`MJ_APLAPC()` 有効化・`MJ_APC` 自動切断・`MJ RGL` 番号表示を改善。

v1.4.0 (2026/12/04)

- (新規) **`micjack_m5`** を追加し、`M5Unified` ベースで M5Stack 全 15 機種（Core / Core2 / CoreS3 / StickC Plus / Plus2 / StickS3 / Atom Lite・Matrix / Atom Echo / AtomS3 / Stamp C3・C3U・S3・Pico / Cardputer / Cardputer-Adv）に対応。
- (新規) **Web インストーラ**（`docs/index.html` / `docs/build_firmware.py`）を追加（Chrome / Edge から全 15 機種へ直接書き込み可能）。
- (新規) **BLE キーボード対応**（`?"BJ SCAN"` / `?"BJ CONN 0"` / `?"BJ JIS"` / `?"BJ US"`、NVS 保存＆起動時自動再接続）を追加し、実機 IchigoJam へ UART で文字入力可能に。
- (新規) **本体ボタン 1.5 秒長押しで SoftAP＋Web キーボード＆2 段階 QR コード表示**（`1/2 Wi-Fi AP` → `2/2 WebKbd`）、**`http://micjack.local/`**（mDNS）、`WIFI_AP_STA` 両立、Mac/PC ダイレクトキー入力に対応。
- (新規) **MixJuice 1.4.1 互換機能**（`MJ APS S`、`MJ TCP <host> <port>` / `MJ TCP CLOSE`、`MJ SLEEP <sec>`、`MJ APC` の `\ ` 空白エスケープ）、**CardKB（`0x5F`）自動認識**、`MJ ROT <0..3>` を追加。

v1.3.1 (2026/11/30)

- (新規) ESP32ボード自動判別（`MJBoard.h`）に対応し、M5Stack Core / M5StickC / M5StickC Plus / M5Atom の定義を整理。
- (更新) IchigoJam R向けの調整（v1.3.0d2 相当）を取り込み。
- (修正) `MJ GKP` / `MJ PKP` の HTTPS 通信（`WiFiClientSecure`）が失敗する不具合を修正。
- (修正) `MJ APL` の Wi-Fi スキャン前に既存接続を切断し、検出失敗時の処理を修正。
- (修正) ESP32 版 `MJSave`（SPIFFS / SD 保存・読込）のファイルクローズ漏れとシリアル出力先を修正。
- (修正) キーボード信号初期化（`initKeybord`）の演算子優先順位・タイムアウト判定、および `MJSerial` の円描画オフセットを修正。

v1.3.0b1 (2020/8/2) 

- (新規) SPIFFSやSDにIchigoJamのプログラムを読み書きできるようになった。
- (新規) M5StickC Plusに対応。
- (修正) M5Stack, M5StickCの表示の不具合を修正。

v1.2.3b4 (2020/7/3) 

- (修正) キーボード入力モードの不具合を修正。

v1.2.3b3 (2020/6/29) 

- (修正) キーボード信号モードでもUARTモードのままになっていた不具合を修正。
- (変更) キーボード信号モードでキーボード初期化されてない場合はUARTで送信するようにした。
- (修正) M5Stack, M5StickC, M5Atomで、CardKBが使えない不具合を修正。
- (修正) M5Atomでキーボード信号モードで入力できない不具合を修正

v1.2.3b2 (2020/6/14) 

- (新規) M5Atomに対応
- (更新) ps2devライブラリ更新に伴う更新。
- (修正) MJ GETRTC (日時を取得)を修正。
- (変更) MJ PSUB # コマンドを再度対応に変更。
- (ほか) IJUtilitiesがESP32系のインストールに対応。

v1.2.2b2 (2020/5/4 ESP32系のみの更新) 

- (新規) ESP32系につながっているIchigoJamのファームの更新に対応 
- (修正) USBシリアルから入出力の不具合を修正。
- (改変) MJ PSUB # コマンドを未対応に変更。

v1.2.2b1 (2020/5/4 ESP32系のみの更新) 

- (新規) LEDの状況を受けるポートを設定(M5StickCでは内蔵LEDに連動) 
- (新規) MJ PSUB # コマンド追加
- (改変) USBシリアルから入出力できるようにした。
- (改変) M5StickCでGROVEポートでキーボード入力対応した。

v1.2.1b1 (2020/4/29)

- (新規) MJ SETRTC (M5StickCのみ：RTCの時間を設定）、MJ GETRTC (日時を取得）コマンドを追加
- (新規) M5Stack / M5StickC版で、CardKBユニットまたはFACESによる文字入力に対応
- (修正) UDPのSoftAP接続に関しての不具合を修正した

v1.2.0b1 (2020/4/19)

- (新規) ESP32系（ESP-WROOM-32モジュール、M5Stack, M5StickC）版を作成
- (修正) 起動時の自動接続の不具合を修正

v1.1.0b2 (2020/3/22)

- (新規) Telloドローンのコントロールに対応しました(現行でEdu未対応)。
- (新規) 8個のアクセス先を登録できるようにしました。
- (変更)UDPの仕様をMixJuiceに合わせて少し変更しました。
- (変更)アクセスポイントSSID名をMixJuiceに合わせてMicJackからMJ-XXXXXXXXXXXX に 変更しました (XX.. には MixJuice の Mac アドレスが入ります)。

v1.0.1b2 (2018/10/10)
 
- (新規) MJ GETSLASTの不具合修正

v1.0.1b1 (2018/10/8)

- (新規) MJ IJKBD追加:IchigoJamでキーボードモードを使う場合
- (新規) MJ GETSHOME追加:GETHOMEのGETS対応版
- (新規) MJ GETSLAST追加:GETLASTのGETS対応版

## バイナリーのインストール

### Web インストーラを使う場合（v1.4.0 / M5Stack 全15機種対応）
1. Google Chrome または Microsoft Edge で **[Web インストーラー](https://micutil.github.io/MicJack/)** を開きます。
2. 機種を選択し、USB 接続した M5Stack へそのまま書き込みます（専用アプリ不要）。
3. IchigoJam 本体の `TXD` ↔ M5 の `RX`、IchigoJam の `RXD` ↔ M5 の `TX`、`GND` ↔ `GND`（**3.3V 系・5V 入力厳禁**）を接続し、IchigoJam 側で `BPS 115200` を実行して使用します。

### 従来の ESP8266 / Arduino IDE を使う場合
Arduino IDE から `MicJack/MicJack.ino` をビルド・書き込みする方法は、[Manual/Manual.md](Manual/Manual.md) をご覧ください。



## 接続に関して（対応機種＆ピン配置）

> ⚠️ ESP8266 / ESP32 / M5Stack の GPIO は **3.3V 専用** です（5V 信号の直結禁止）。
> M5Stack 系・汎用 ESP32 系のピンは **`micjack_m5`（v1.4.0 / Web インストーラー対応）** 準拠です。

| 機種 | TX (→`RXD`) | RX (←`TXD`) | I2C (CardKB) | `KBD1` (CLK) / `KBD2` (DATA) (#1) | IchigoJam `LED` 入力 → 出力先 | 備考 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **M5Stack Core** | G17 | G16 | G21 / G22 | G21 / G22 *(I2C共用)* | G35 → G2 + 画面仮想 LED | 320×240 LCD / SD |
| **M5Stack Core2** | G14 | G13 | G32 / G33 | G32 / G33 *(I2C共用)* | G35 → 画面仮想 LED | 320×240 LCD / タッチ BtnA / SD |
| **M5Stack CoreS3** | G17 | G18 | G2 / G1 | G2 / G1 *(I2C共用)* | G8 → 画面仮想 LED | 320×240 LCD / タッチ BtnA / SD |
| **M5StickC Plus** | G0 | G26 | G32 / G33 | G33 / G32 *(I2C共用)* | G36 → G10 (赤 LED) + 画面 | 135×240 LCD / BtnA |
| **M5StickC Plus2** | G0 | G26 | G32 / G33 | G33 / G32 *(I2C共用)* | G36 → 画面仮想 LED *(※)* | ※G19 BL競合回避 |
| **M5StickS3** | G43 | G44 | G9 / G10 | G9 / G10 *(I2C共用)* | G7 → 画面仮想 LED | 135×240 LCD / BtnA |
| **M5Atom Lite / Matrix** | G22 | G19 | G26 / G32 | G21 / G25 | G33 → G27 (RGB LED) | RGB LED / Btn |
| **M5Atom Echo** | G21 | G25 | G26 / G32 | G26 / G32 *(I2C共用)* | — → G27 (RGB LED) | I2S スピーカー (`G19/22/33`) 回避 |
| **M5AtomS3** | G6 | G5 | G2 / G1 | G7 / G8 | G38 → 画面仮想 LED | 128×128 LCD / Btn |
| **M5Stamp C3 / C3U** | G21 | G20 | G8 / G10 | G4 / G5 | G6 → G2 (RGB LED) | RGB LED / Btn |
| **M5Stamp S3 / S3A** | G43 | G44 | G13 / G15 | G7 / G9 | G5 → G21 (RGB LED) | RGB LED / Btn |
| **M5Stamp Pico** | G22 | G21 | G32 / G33 | G18 / G19 | G25 → G27 (RGB LED) | RGB LED / Btn |
| **M5Cardputer (V1.0/1.1)** | G43 | G44 | G2 / G1 | G2 / G1 *(I2C共用)* | — → 画面仮想 LED | 空き外部ピン 4 本のみ |
| **M5Cardputer-Adv** | G43 | G44 | G2 / G1 | G1 / G2 *(I2C共用)* | G13 → 画面仮想 LED | 14P EXT (`G13`) 対応 / SD |
| **汎用 ESP32** (`GENERIC_ESP32`) | G17 | G16 | G21 / G22 | G21 / G22 *(I2C共用)* | G15 → G2 (内蔵 LED) | `src/board_config.h` 準拠 |
| **汎用 ESP32-C3** (`GENERIC_ESP32C3`) | G21 | G20 | G4 / G5 | G4 / G5 *(I2C共用)* | G6 → G8 (内蔵 LED) | `src/board_config.h` 準拠 |
| **汎用 ESP32-S3** (`GENERIC_ESP32S3`) | G17 | G18 | G8 / G9 | G8 / G9 *(I2C共用)* | G10 → G48 (RGB LED) | `src/board_config.h` 準拠 |
| **ESP8266** *(従来版 `MicJack.ino`)* | G1 (`TX`) | G3 (`RX`) | — | G13 / G16 | G14 → G2 | 接続 LED G12 / POST G4 / GET G5 |

> 💡 **(#1)** `KBD1/KBD2` は `?"MJ KBD"`（または `?"MJ IJKBD"`）で PS/2 キーボード出力モードを有効にした時のみ駆動します（デフォルトの `?"MJ UART"` 時は CardKB 用 I2C を邪魔しません）。また、`IchigoJam LED 入力` は `INPUT` 監視し、本体 LED（または画面右上の仮想 LED）へリアルタイム反映します。
> 💡 汎用 ESP32 系（`TX=17, RX=16, KBD=21/22` 等）のピン割り当ては従来版 `MicJack.ino` と互換です（従来版で SD カードを使う場合は `CS=G5 / MOSI=G23 / MISO=G19 / SCK=G18`）。


## Wi-Fi の繋げ方

IchigoJam 側で `BPS 115200` を設定したあと、`?"..."` でコマンドを送ります。

1. **周囲の Wi-Fi を探す**
   ```basic
   ?"MJ APL
   ```
2. **Wi-Fi ルーターへ接続する（設定は自動保存・次回起動時に自動再接続）**
   ```basic
   ?"MJ APC your-ssid your-password
   ```
   - SSID やパスワードに **半角スペース** が含まれる場合は、スペースの前に `\` を付けて `\ ` としてください（`\` 本体は `\\`）。例：`?"MJ APC My\ WiFi pass\ 1234`
3. **接続状態を確認する**
   - `?"MJ APS`：接続状態・IP アドレスなどを表示
   - `?"MJ APS S`：MixJuice 1.4.1 互換の 1 行ステータス表示
4. **複数の接続先を切り替える / SoftAP を立てる**
   - `?"MJ RGA <ssid> <pass>` で登録、`?"MJ RGL"` で一覧、`?"MJ RGC <番号>"` で切り替え接続。
   - 屋外やルーターがない環境では `?"MJ SOFTAP <ssid> <pass>"`（または画面付き機種で `BtnA` 長押し）で MicJack 自身がアクセスポイントになります。


## キーボードの使い方（BLE / CardKB / Web キーボード）

`micjack_m5` では、以下の 3 種類の方法で IchigoJam へ文字入力ができます（UART 経由で送信）。

### 1. BLE キーボード（Bluetooth Low Energy）
1. BLE キーボードをペアリング待機状態にします。
2. IchigoJam から周辺をスキャンして接続します（一度繋ぐと自動保存され、次回起動時から自動再接続します）。
   ```basic
   ?"BJ SCAN
   ?"BJ CONN 0
   ```
3. 記号の位置がずれる場合は、キーボードに合わせて配列を手動切替してください（設定は保存されます）。
   ```basic
   ?"BJ JIS
   ```
   （US 配列に戻す場合は `?"BJ US`）
4. `BJ STAT`（状態確認）、`BJ DISC`（切断）、`BJ FORGET`（接続情報消去）も利用できます。

### 2. CardKB（M5Stack Unit CardKB）
- 各機種の Grove / I2C 端子（`SDA` / `SCL`）に **CardKB（アドレス `0x5F`）** を繋ぐだけで自動認識し、そのまま入力できます（設定コマンド不要）。

### 3. Web キーボード（PC / Mac / スマホ）
1. **起動方法**：IchigoJam から `?"MJ SVR` を実行するか、画面付き M5Stack の **`BtnA` を 1.5 秒長押し** します。
   - `BtnA` 長押し時は、Wi-Fi 未接続または AP モード時に SoftAP を起動し、液晶に **2 段階の QR コード**（`1/2 Wi-Fi 接続用 QR` → `2/2 Web キーボード URL QR`）を表示します。
2. **ブラウザでアクセス**：同じネットワークの PC / スマホから **`http://micjack.local/`**（または画面に表示された IP アドレス）を開きます。
3. **操作方法**：
   - **PC / Mac**：画面を開いたままキーボードをタイプするとダイレクト入力でき、テキスト欄から 1 行送信も可能です。
   - **スマホ**：画面内の **「IchigoJam KB」** ボタン（`/ijkbl.html`）を押すと IchigoJam 用の仮想キーボードが表示されます。
   - ※ `micjack_m5` は外付け IchigoJam と UART（115200bps）で接続する方式のため、IchigoJam 本体の VRAM 全画面ドットミラーリング機能はありません。

#### 各機種の `BtnA`（1.5 秒長押しで QR / SoftAP 起動）の場所
| 機種 | ボタンの物理位置 | GPIO |
|---|---|---|
| **M5Stack Core** | 正面液晶下の **一番左の物理ボタン** | `G39` |
| **M5Stack Core2 / CoreS3** | 画面下枠の **左の赤丸タッチエリア** | タッチ `BtnA` |
| **M5StickC Plus / Plus2** | 正面液晶下の **`M5` ロゴボタン** | `G37` |
| **M5StickS3** | 正面液晶下の **フロントボタン (`KEY1`)** | `G11` |
| **M5Atom Lite / Matrix / Echo** | **本体天面（LED/マトリクス面）全体** | `G39` |
| **M5AtomS3** | **正面の液晶パネル全体** | `G41` |
| **M5Stamp C3 / C3U / Pico** | **基板中央の小さな押しボタン** | `G3` / `G9` / `G39` |
| **M5Stamp S3 / S3A** | **基板上の小さな押しボタン** | `G0` |
| **M5Cardputer / Cardputer-Adv** | 本体側面（USB-C・電源側）の **`G0` 物理ボタン** | `G0` |
| **汎用 ESP32 / S3 / C3** | 基板上の **`BOOT` ボタン** | `G0` / `G0` / `G9` |


## コマンド一覧

|コマンド名 |機能|
|----------------|-------|
| MJ APC / TJ APC / FP APC | WiFiアクセスポイントに接続（`\ ` 空白エスケープ対応） |
| MJ APCHEX | SSID・パスワードを16進文字列（HEX）で指定してWi-Fi接続 |
| MJ APD / TJ APD / FP APD | Wi-Fi接続を切断 | 
| MJ APL / TJ APL / FP APL | WiFiアクセスポイントの一覧を表示 |
| MJ APS / TJ APS / FP APS | WiFiアクセスポイントへの接続を確認 |
| MJ APS S | 接続中のWi-Fi SSID名を文字列で表示（MixJuice 1.4.1互換） |
| MJ SSID | WiFiアクセスポイントのSSIDの表示、デフォルトのSSIDを設定 |
| MJ SOFTAP | SoftAPのSSID名とIPを表示、SSIDとパスワードを設定 |
| MJ PWD | デフォルトのSSIDのパスワードを設定 |
| MJ RGA / TJ RGA | WiFiアクセスポイントのSSIDとパスワードを登録 |
| MJ RGC / TJ RGC | RGAで登録したWiFiアクセスポイントに登録番号で接続 |
| MJ RGL / TJ RGL | REGAPで登録したWiFiアクセスポイントの一覧を表示 |
| MJ RGD / TJ RGD | RGAで登録したWiFiアクセスポイントを消去 |
| MJ LIP | ローカルIPを表示 |
| MJ GET | HTTPでGET通信 |
| MJ GETS | HTTPSでGET通信 |
| MJ GETHOME | 設定したデフォルトページをGET通信 |
| MJ GETSHOME | 設定したデフォルトページをGETS通信 |
| MJ GETLAST | 最後に通信したページをGET通信 |
| MJ GETSLAST | 最後に通信したページをGETS通信 |
| MJ PROXY | Proxyの設定および表示 |
| MJ PORT | ポート番号の設定および表示 |
| MJ POST ... | HTTPでPOST送信 |
| MJ POSTS ... | HTTPSでPOST送信 |
| MJ PCT | HTTPSでPOST送信でのコンテントタイプを指定 |
| MJ GKP | Kidspod.clubからHTTPでGET通信 |
| MJ PKP | Kidspod.clubにHTTPでPOST送信 |
| MJ QGKP | kidspod.clubからIchigonQuestのプログラムをHTTPでGET通信 |
| MJ QPKP | Kidspod.clubにIchigonQuestのプログラムをHTTPでPOST送信 |
| MJ QSEND | chigonQuestのHEXプログラムを送信します。 |
| MJ UART | HTTPでの入力操作でUARTで送信 |
| MJ KBD | HTTPでの入力操作でキーボード信号として送信 |
| MJ IJKBD | IchigoJamでHTTPでの入力操作でキーボード信号として送信する場合 |
| MJ SPW | HTTPでGET通信において、文字送信遅延の設定 |
| MJ MACADDR | MACアドレスを表示 |
| MJ MAC | MACアドレスを表示(MixJuiceと同じ表示形式) |
| MJ SLEEP | スリープ(節電モード / `0〜4000` 秒)|
| MJ PMODE | ESP-WROOM-02のピンモード設定 |
| MJ DWRT| ESP-WROOM-02でdigitalWriteを実行 |
| MJ DREAD | ESP-WROOM-02でdigitalReadを実行 |
| MJ AWRT | ESP-WROOM-02でanalogWriteを実行 |
| MJ AREAD | ESP-WROOM-02でanalogReadを実行 |
| MJ MJVER | MicJackのバージョン番号を表示 |
| MJ CONF | 機種名・Wi-Fi・モード・BLE・ピン設定を一覧表示 |
| MJ RESET | 前回の起動・リセット原因（POR / BROWNOUT / WDT等）を表示 |
| MJ SVR / MJ SVR STOP | サーバーを起動 / 停止（`http://micjack.local/` 対応、本体ボタン1.5秒長押しでも起動＋QR表示） |
| MJ UDP START | UDPを起動 |
| MJ UDP STOP | UDPを停止 |
| MJ UDP MSG | 最後に使ったリモートIP/PortにデータをUDPで送信 |
| MJ UDP | 指定したリモートIP/PortにデータをUDPで送信 |
| MJ TCP / MJ TCP CLOSE | TCPサーバーへ接続し双方向通信 / 切断（MixJuice 1.4.0互換） |
| MJ SETRTC | RTCの時間を合わせます（M5StickCのみ） |
| MJ GETRTC | 日時時間を取得 引数=なし or 1〜9 |
| MJ ROT 0..3 | LCD 画面の回転設定（`micjack_m5`） |
| MJ PSUB | ESP32系でUSBシリアルの入出力 引数 0 or 1 |
| MJ LOAD 数 | IchigoJamのプログラムを読込ます |
| MJ SAVE 数 | IchigoJamのプログラムを保存します |
| MJ FILES | 保存されているプログラムをリスト表示します |
| MJ DIR | IchigoJamのプログラムを読込ます。/がroot, /filesに保存されてます |
| MJ DELETE 数 | 保存されているプログラムを消去します |
| BJ SCAN / MJ BTS | 周囲の BLE キーボードをスキャン（`micjack_m5`） |
| BJ CONN / MJ BTC | BLE キーボードへ接続＆NVS 保存（起動時自動再接続） |
| BJ JIS / BJ US | BLE キーボードの配列を JIS / US に切り替え＆NVS 保存 |
| BJ STAT / BJ DISC / BJ FORGET | BLE キーボード状態確認 / 切断 / ペアリング消去 |
| TJ INIT / FP INIT | Tello操作を開始 |
| TJ START / FP START | Tello操作を開始 |
| TJ CLOSE | Tello操作を終了 |
| TJ STATE | Telloの情報を取得 |
| TJ RESON | Telloのコマンド実行後の結果を表示 |
| TJ RESOFF | Telloのコマンド実行後の結果を非表示 |
| TJ Qxxx | FPに準じたTelloのQueueコマンドを送信 |
| TJ xxxx / TJ S xxxx | Telloのコマンドを送信 |


## 注意・免責 

- SPIFFSを使用しています。SPIFFSにデーターを転送するためのセットアップを行う必要が あります。以下のURLの「[Arduino IDE に ESP8266 SPIFFS ファイルシステムアップローダー をインストールする方法](https://www.mgo-tec.com/spiffs-filesystem-uploader01-html)」などを参考にしてください。
- ドローンのコントロールは、ぶつけたことによる、ドローンの破損、その他の破損、怪我などに十分気をつけて行って下さい。
- なお、MicJack関連を利用したことによるいかなるトラブルに関して、私は一切の責任を負いません。十分に注意して行ってください。
- **生成 AI の利用について**：本プロジェクトの一部のソースコード・ドキュメント等の作成には生成 AI を利用しています。内容をご確認のうえ、自己責任でご利用ください。

## ライセンス

- **プログラム / ソースコード / ドキュメント**: **MIT License**（Copyright (c) Michio Ono (Micono Utilities)、詳細は [LICENSE](LICENSE) を参照）
- **同梱フォント（`.ttf`）**:
  - `IchigoJam-1.2.ttf` / `IchigoJam-for-Display-1.2.ttf`: 元となるドットフォントは `CC BY IchigoJam`（https://ichigojam.net/）、TrueType 派生フォントは `CC BY Michio Ono (Micono Utilities)`（https://ijutilities.micutil.com）
  - `IchigoLatte-for-Display.ttf`: `CC BY Michio Ono (Micono Utilities)`（http://il.micutil.com）
- **使用ライブラリ**: Arduino-ESP32 / ESP8266 Arduino Core / M5Unified / NimBLE-Arduino 等は各作者・プロジェクトのライセンスに従います。
