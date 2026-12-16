# APROMER
Arduino製EEPROM用ROMライターのソフトウェアです。

[MEEPROMMER](https://github.com/mkeller0815/MEEPROMMER)のハードウェアとArduino Nanoを前提として設計されています

AT28C64用ですがPythonの`assert len(data) <= 8192`を`32768`に変えればAT28C256でも動くはずです(未検証)

## 使い方
### 1.動作確認
Arduino IDEでromwriter.inoを開き、Arduinoに書き込みます

シリアルモニタを開き、速度を115200baud,改行設定をLFにします

READYと表示されることを確認します

`R 0 10`と送信すると先頭16バイトが読み出されます

確認が終わったら**シリアルモニタを閉じて**ください

### 2. PC側の準備
`pip install pyserial`でpyserialをインポートします

テスト用バイナリは以下のように生成することができます

0x00〜0xFFの繰り返しを8KB分です

`python -c "open('image.bin','wb').write(bytes(range(256))*32)"`

### 3.書き込み
`python path/to/main.py path/to/port write path/to/bin`

`path/to/port`には`/dev/cu.usbserial-xxxx`(Mac),`/dev/ttyUSB0`(Linux)のようなポートを入力します

Windowsはデバイスマネージャーで確認できます

`write done`→`verify OK`と表示されれば成功です
