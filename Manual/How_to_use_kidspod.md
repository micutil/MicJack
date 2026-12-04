# Kidspod.club の使い方（MicJack）

MicJack を使うと、IchigoJam のプログラムを PC や SD カードを使わずに直接 **kidspod.club** へアップロード（保存）したり、ダウンロード（読み込み）したりできます。

---

## 事前準備

1. IchigoJam と MicJack（または `micjack_m5`）を UART 接続し、IchigoJam で通信速度を合わせます。
   - `micjack_m5`（M5Stack / ESP32 版）の場合: `BPS 115200`
   - 従来の ESP8266 版 MicJack の場合: 初期設定のボーレート（例: `BPS 115200`）
2. Wi-Fi に接続します（すでに設定済みの場合は自動接続されます）。

```basic
?"MJ APC your-ssid your-password
```

※ SSID やパスワードに半角スペースを含む場合は、半角スペースの前に `\` を付けて `\ ` として指定してください。

---

## 1. プログラムを kidspod.club にアップロード（保存）する

1. PC やスマートフォンのブラウザで [https://kidspod.club/](https://kidspod.club/) を開き、ログインします。
2. 新規投稿またはプログラム作成画面で、保存先のプログラム番号（例: `195`）と 5 桁のアップロード用番号（例: `7xxxx`）を確認します。
3. IchigoJam にアップロードしたいプログラムが書かれている状態で、以下の順番に実行します。

```basic
?"MJ PKP 195:7xxxx
LIST
?"MJ POST END
```

> [!TIP]
> 本家 MixJuice の `MJ POST` を使う場合は以下に相当します：
> ```basic
> ?"MJ POST START kidspod.club/mj/195:7xxxx
> LIST
> ?"MJ POST END
> ```
> MicJack では `MJ PKP <プログラム番号>:<パスコード>` で URL を省略してシンプルに送信できます。

4. 送信が完了すると `OK` 等の応答が返り、kidspod.club 上にプログラムが保存されます。

---

## 2. kidspod.club からプログラムをダウンロード（読み込み）する

kidspod.club に公開されているプログラム（例: プログラム番号 `195`）を IchigoJam に読み込むには、`NEW` でメモリを消去したあと `MJ GKP` を実行します。

```basic
NEW
?"MJ GKP 195
```

> [!TIP]
> 本家 MixJuice の `MJ GET` を使う場合は以下に相当します：
> ```basic
> ?"MJ GET kidspod.club/mj/195
> ```

---

## 関連コマンド

| コマンド | 説明 |
|---|---|
| `MJ PKP <id>:<pass>` | kidspod.club へ `LIST` 内容を POST 送信開始（終了時は `MJ POST END`） |
| `MJ GKP <id>` | kidspod.club からプログラムを取得して IchigoJam に入力 |
| `MJ POST END` | `MJ PKP` / `MJ POST START` のデータ送信を終了して確定 |
| `MJ POST CANCEL` | 送信中の POST をキャンセルして破棄 |

---

- [MicJack マニュアル (Manual)](Manual.md)
- [MicJack コマンドリファレンス (MJRefer)](MJRefer.md)
- [Tello プログラミングガイド](How_to_program_for_Tello.md)
