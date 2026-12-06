# Arduinoを使った駐車支援装置

超音波センサーで正面の障害物までの距離を測り、LCDに距離と状態を表示する学習用の駐車支援装置です。障害物が近づくにつれて、LEDが緑から黄、赤へ切り替わります。黄色でブザーが鳴り始め、赤になると音の間隔が短くなります。

![動作中の完成品。前面のLCDに測定距離とSAFEを表示。](docs/parking-assist.png)

## 使用部品

- Arduino UNO R4 WiFi
- 超音波センサー HC-SR04
- I²C接続のLCD1602（16文字×2行、スケッチの設定アドレスは `0x27`）
- LED 3個（緑・黄・赤）と電流制限抵抗
- パッシブブザー
- ブレッドボード、ジャンパ線

## 配線

| 部品・信号 | Arduino側の接続先 |
| --- | --- |
| HC-SR04 TRIG | D9 |
| HC-SR04 ECHO | D10 |
| LCD SDA | SDA（A4） |
| LCD SCL | SCL（A5） |
| 緑LEDのアノード | D3（抵抗を直列に接続） |
| 黄LEDのアノード | D6（抵抗を直列に接続） |
| 赤LEDのアノード | D4（抵抗を直列に接続） |
| パッシブブザーの＋端子 | D5 |

HC-SR04とLCDのVCCは5 Vに接続します。センサーとLCDのGND、各LEDのカソード、ブザーの−端子はArduinoのGNDに接続します。[Arduino UNO R4 WiFiのピン配置](https://docs.arduino.cc/hardware/uno-r4-wifi/)

## 動作のしくみ

スケッチは80 ms間隔を目安にTRIGへ10 µsのパルスを送り、ECHOがHIGHになっている時間を測ります。その時間（µs）に `0.01723` を掛けて距離（cm）に換算し、3 cm未満は3 cmとして扱い、整数に丸めます。ECHOの立ち上がりと立ち下がりの待ち時間には、それぞれ30 msのタイムアウトを設けています。

| 判定に使う距離 | LCDの状態表示 | LED | ブザー（鳴る時間／休止時間） |
| --- | --- | --- | --- |
| 151 cm以上、または測定失敗 | `OUT` | 全消灯 | 無音 |
| 101〜150 cm | `SAFE` | 緑 | 無音 |
| 51〜100 cm | `CAUTION` | 黄 | 4,000 Hz、80 ms／400 ms |
| 3〜50 cm | `STOP!` | 赤 | 4,500 Hz、120 ms／120 ms |

LCDの1行目には測定した距離が表示されます。151 cm以上でも測定値は表示され、測定に失敗したときは `---` が表示されます。2行目には状態が表示されます。LCDの更新判定は250 ms間隔で行い、文字列が変わった行だけを書き換えます。

### 実装の工夫 — ブザーの鳴動制御

`updateBuzzer()` は `millis()` の経過時間で鳴動と休止を切り替えます。ブザーのために `delay()` で待つ必要がないので、休止中もメインループで距離測定とLCDの更新を続けられます。状態が変わったときは、いったん音を止めて新しいパターンの休止から始めます。[鳴動制御のコード](sketch_jan23a/sketch_jan23a.ino#L92)

## Arduino IDEでの起動

1. Arduino IDEのボードマネージャーで `Arduino UNO R4 Boards` をインストールします。
2. ライブラリマネージャーで `LiquidCrystal I2C`（Frank de Brabander）をインストールします。`Wire` はボードパッケージに含まれます。[ライブラリの情報](https://docs.arduino.cc/libraries/liquidcrystal-i2c/)
3. [sketch_jan23a.ino](sketch_jan23a/sketch_jan23a.ino) を `sketch_jan23a` フォルダーごと取得し、Arduino IDEで開きます。
4. ArduinoをUSBで接続し、ボードに `Arduino UNO R4 WiFi`、ポートに接続先を選びます。「検証」でコンパイルし、「書き込み」でボードに転送します。
5. センサーの正面で障害物を動かし、LCDの距離表示、LEDの切り替え、ブザーの間隔を確認します。

Arduino CLIでコンパイルを確認した構成は `Arduino UNO R4 Boards 1.5.2` と `LiquidCrystal I2C 1.1.2` です。このライブラリは対応アーキテクチャをAVRと宣言しているため、UNO R4 WiFi向けのビルド時に互換性の警告が出ます。
