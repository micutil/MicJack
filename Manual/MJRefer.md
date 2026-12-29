# MicJack コマンドリファレンス（MJRefer）

MicJack で使用できるすべてのコマンド（`MJ` / `TJ` / `FP` / `BJ`）のリファレンスです。
IchigoJam BASIC からは、すべて `?"..."`（シリアル出力）を使ってコマンドを送信します。

> [!NOTE]
> `micjack_m5`（M5Stack / ESP32 版）では通信速度は **115200 bps** 固定です。使用前に IchigoJam 側で `BPS 115200` を実行してください。

---

## 1. システム・情報コマンド

| コマンド | 説明 | 応答例 |
|---|---|---|
| `MJ VER` | MicJack のファームウェアバージョンを表示 | `'MicJack 1.4.0 ...` |
| `MJ CONF` | 機種名・Wi-Fi・モード (`UART`/`KBD`)・BLE・ピン設定を一覧表示 | `'BOARD: ...` |
| `MJ RESET` | ESP32 の前回の起動・リセット原因（`POR`, `BROWNOUT`, `WDT` 等）を表示 | `'RESET: POR ...` |
| `MJ HELP` | 簡易ヘルプ・コマンド一覧を表示 | — |
| `MJ ROT` | （画面付き機種）現在の画面回転角度を表示 | `'ROT 0` |
| `MJ ROT <deg>` | （画面付き機種）画面回転角度を変更（`0`, `90`, `180`, `270`） | `'ROT OK` |
| `MJ SLEEP <sec>` | ESP32 を `<sec>` 秒（`0`〜`4000`）ディープスリープさせる。`0` または省略時はタイマー復帰なし（リセット等で復帰） | `'SLEEP 10s` |

---

## 2. Wi-Fi 接続・アクセスポイント管理

| コマンド | 説明 |
|---|---|
| `MJ APL` | 周辺の Wi-Fi アクセスポイントをスキャンして一覧表示 |
| `MJ APC <ssid> <pass>` | 指定した Wi-Fi（SSID・パスワード）へ接続。設定は自動保存され次回起動時も自動接続。**半角スペースを含む場合は `\ ` とエスケープ**（`\` 本体は `\\`） |
| `MJ APCHEX <hex_ssid> [hex_pass]` | SSID とパスワードを **16進文字列（HEX）** で指定して接続（記号・空白・大文字小文字混在対策） |
| `MJ SSID <ssid>` | 接続先 SSID のみを設定（パスワードと分けて設定する場合） |
| `MJ PWD <pass>` | 接続先パスワードのみを設定 |
| `MJ APD` | 現在の Wi-Fi 接続を切断 |
| `MJ APS` | Wi-Fi 接続状態・IP アドレス・MAC アドレス等の詳細を表示 |
| `MJ APS S` | **MixJuice 1.4.1 互換**：1 行の簡易ステータスを返す（接続済み / 未接続） |
| `MJ SOFTAP <ssid> [pass]` | MicJack 自身が Wi-Fi アクセスポイント（SoftAP）として起動（パスワード 8 文字以上、省略時はオープン） |
| `MJ RGA <ssid> <pass>` | 接続先プロファイルを追加登録（最大複数件保存） |
| `MJ RGL` | 登録済み Wi-Fi プロファイル一覧を表示 |
| `MJ RGC <index>` | 指定番号の登録済みプロファイルへ接続 |
| `MJ RGD <index>` | 指定番号の登録済みプロファイルを削除 |

---

## 3. HTTP / HTTPS 通信・Kidspod 連携

IchigoJam BASIC のプログラムや Web データを取得・送信します。

### 基本的な HTTP / HTTPS リクエスト

| コマンド | 説明 |
|---|---|
| `MJ GET <url>` | 指定 URL に HTTP GET 送信し、受信結果を IchigoJam へ入力（`http://` 省略可） |
| `MJ GETS <url>` | HTTPS（TLS）で GET 送信 |
| `MJ GETHOME <url>` | `MJ GET` でベース URL を省略した際のデフォルトホストを設定 |
| `MJ GETSHOME <url>` | `MJ GETS` でベース URL を省略した際のデフォルトホストを設定 |
| `MJ POST START <url>` | HTTP POST 送信モードを開始。続けて `LIST` 等で本文を送り、最後に `MJ POST END` を実行 |
| `MJ POSTS START <url>` | HTTPS POST 送信モードを開始 |
| `MJ POST END` | POST 本文の送信を完了してリクエストを実行（`MJ POSTS END` も同じ） |
| `MJ POST CANCEL` | 送信中の POST を中止して破棄（`STOP` / `ESC` でも同じ） |
| `MJ PCT <content-type>` | POST 時の `Content-Type` ヘッダを変更 |
| `MJ PROXY <host> <port>` | プロキシサーバーを設定 |
| `MJ PORT <port>` | デフォルトポートを変更 |
| `MJ SPW <wait_ms>` | シリアル出力時の 1 行ごとのウェイト調整（取りこぼし防止用） |

### Kidspod.club 専用コマンド

| コマンド | 説明 |
|---|---|
| `MJ GKP <id>` | `kidspod.club` のプログラム番号 `<id>` を取得して IchigoJam に読み込む |
| `MJ PKP <id>:<pass>` | `kidspod.club` へのアップロードを開始（続けて `LIST` → `?"MJ POST END`） |
| `MJ GSP [<name>]` | GitHub 上の公式サンプルプログラム一覧を表示（引数なし）、または指定サンプル（`.bas`）を取得して読み込む |

---

## 4. TCP / UDP 通信・時刻同期（NTP）

### TCP クライアント（MixJuice 1.4.1 互換）

| コマンド | 説明 |
|---|---|
| `MJ TCP <host> <port>` | 指定ホスト・ポートへ TCP 接続し、透過ブリッジモードに入る（以降の入力はそのまま相手へ送信、受信データも出力） |
| `MJ TCP CLOSE` | TCP 接続を閉じてコマンドモードに戻る |

### UDP 通信

| コマンド | 説明 |
|---|---|
| `MJ UDP START [port]` | 指定ポート（省略時はデフォルト）で UDP 待ち受けを開始 |
| `MJ UDP STOP` | UDP 待ち受けを停止 |
| `MJ UDP <host> <port> <msg>` | 指定ホスト・ポートへ UDP パケットを送信 |
| `MJ UDP MSG <msg>` | 直前に通信した相手（または設定済み相手）へ UDP メッセージ送信 |

### NTP 時刻取得（RTC）

| コマンド | 説明 |
|---|---|
| `MJ SETRTC` | NTP サーバーから現在時刻を同期 |
| `MJ GETRTC [mode]` | 同期済み現在時刻を取得して表示（`MJ NTP` も同様）。`mode` で出力形式を指定可能 |

---

## 5. ファイル保存（内蔵 SPIFFS / SD カード）

### 内蔵フラッシュ（SPIFFS）

| コマンド | 説明 |
|---|---|
| `MJ SAVE [name\|num]` | 現在の IchigoJam プログラム（`LIST`）を内蔵 SPIFFS に保存（例: `MJ SAVE 0` / `MJ SAVE GAME`） |
| `MJ LOAD [name\|num]` | SPIFFS からプログラムを読み込む |
| `MJ DELETE <name\|num>` | SPIFFS 上のファイルを削除 |
| `MJ FILES` / `MJ DIR` | SPIFFS に保存されているファイル一覧を表示 |

### SD カード（SD スロット搭載機種 / SPI 接続時）

| コマンド | 説明 |
|---|---|
| `MJ SDINIT` | SD カードを初期化・マウント |
| `MJ SDSAVE <name\|num>` | 現在のプログラムを SD カードに保存 |
| `MJ SDLOAD <name\|num>` | SD カードからプログラムを読み込む |
| `MJ SDDEL <name\|num>` | SD カード上のファイルを削除（`MJ SDDELETE` も同じ） |
| `MJ SDDIR` / `MJ SDFILES` | SD カード内のファイル一覧を表示 |
| `MJ SDWRITE <path> <text>` | 指定ファイルへテキストを書き込み |
| `MJ SDREAD <path>` | 指定ファイルの内容を読み出して表示 |

---

## 6. Web サーバー（Web キーボード）

| コマンド | 説明 |
|---|---|
| `MJ SVR` / `MJ SERVER` | Web サーバーを起動（`http://micjack.local/` または IP アドレスでアクセス可能）。Web ターミナル `/term.html`、カナ/キャラ対応 Web キーボード `/keyboard.html`、従来仮想キーボード `/ijkbl.html` に対応 |
| `MJ SVR STOP` / `MJ SERVER STOP` | Web サーバーを停止 |
| `MJ I2C` / `MJ I2C SCAN` | （ESP32 版）I2C バス上の接続デバイスアドレスをスキャンして一覧表示 |
| `MJ KBD` / `MJ IJKBD` | キー入力の送信先を PS/2 信号線（`KBD1`/`KBD2`）モードに切り替え（NVS 保存）。`IJKBD` は `RESET` 送信も実施 |
| `MJ UART` | キー入力の送信先を UART（標準）モードに戻す（NVS 保存） |
| `MJ VOL [0..100]` | （オーディオ対応機種）音量設定・取得 |

> [!TIP]
> 画面付き M5Stack デバイスでは **`BtnA` を 1.5 秒長押し** することでも Web サーバー（未接続時は SoftAP + 2 段階 QR コード表示）を起動できます。

---

## 7. BLE キーボード制御（`BJ` / `MJ BT*`）

`micjack_m5` で Bluetooth Low Energy キーボードを直接接続するためのコマンドです。

| コマンド | `MJ` エイリアス | 説明 |
|---|---|---|
| `BJ SCAN` | `MJ BTS` | 周辺の BLE HID キーボードをスキャンして番号付きで一覧表示 |
| `BJ CONN <idx>` | `MJ BTC <idx>` | スキャン結果の `<idx>` 番のキーボードに接続（アドレスを保存し次回以降自動再接続） |
| `BJ DISC` | `MJ BTD` | 接続中の BLE キーボードを切断 |
| `BJ FORGET` | `MJ BTF` | 保存されている自動再接続先キーボード情報を消去 |
| `BJ STAT` | `MJ BTL` | 現在の BLE キーボード接続状態・配列モードを表示 |
| `BJ JIS` | — | キー配列を **JIS（日本語 106/109）配列** に設定（保存） |
| `BJ US` | — | キー配列を **US（英語 101/104）配列** に設定（保存） |

---

## 8. Tello ドローン制御コマンド（`TJ` / `FP`）

`TJ` と `FP` は同じ動作をします（例：`TJ TAKEOFF` と `FP TAKEOFF` は等価）。

### 接続・キュー・状態取得

| コマンド | 説明 |
|---|---|
| `TJ COMMAND` | SDK モード開始 |
| `TJ CLOSE` | UDP ソケットを閉じる |
| `TJ RESON` / `TJ RESOFF` | Tello からの応答文字列を IchigoJam へ返す（ON/OFF） |
| `TJ QCLR` | コマンドキューをクリア |
| `TJ QGO` | キューに溜めた飛行コマンドを順番に実行 |
| `TJ STATE` | 機体テレメトリ（ポート 8890）を取得 |

### 飛行・アクション・設定・クエリ

- **離着陸・停止**: `TJ TAKEOFF`, `TJ LAND`, `TJ EMERGENCY`, `TJ STOP`
- **移動**: `TJ UP <x>`, `TJ DOWN <x>`, `TJ LEFT <x>`, `TJ RIGHT <x>`, `TJ FORWARD <x>`, `TJ BACK <x>`（`20`〜`500` cm）
- **短縮表記**: `TJ U <x>`, `TJ D <x>`, `TJ L <x>`, `TJ R <x>`, `TJ F <x>`, `TJ B <x>`, `TJ TR <deg>`（右回転）, `TJ TL <deg>`（左回転）, `TJ FL <dir>`（フリップ）
- **回転**: `TJ CW <x>`, `TJ CCW <x>`（`1`〜`360` 度）
- **特殊飛行**: `TJ FLIP <l|r|f|b>`, `TJ GO <x> <y> <z> <speed>`, `TJ CURVE <x1> <y1> <z1> <x2> <y2> <z2> <speed>`
- **設定**: `TJ SPEED <10..100>`, `TJ RC <a> <b> <c> <d>`, `TJ WIFI <ssid> <pass>`, `TJ AP <ssid> <pass>`, `TJ STREAMON`, `TJ STREAMOFF`, `TJ MON`, `TJ MOFF`, `TJ MDIRECTION <0|1|2>`
- **ステータス取得 (`TJ S ...`)**: `SPEED`, `BATTERY`, `TIME`, `WIFI`, `SDK`, `SN`, `HEIGHT`, `TEMP`, `ATTITUDE`, `BARO`, `ACCELERATION`, `TOF`

---

- [MicJack マニュアル (Manual)](Manual.md)
- [Tello プログラミングガイド](How_to_program_for_Tello.md)
- [Kidspod.club の使い方](How_to_use_kidspod.md)
