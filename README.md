# MimicZ-Pico

MimicZ-Pico は、くにちこ氏(@kunichiko)の開発した [MimicX](https://kunichiko.ohnaka.jp/products/mimicx) を X68000 Z で使うための USB アダプタです。

Raspberry Pi Pico W / Pico 2 W にファームウェアを書き込むことで、[Mimic-X アプリ](https://github.com/kunichiko/MimicX-app)からの BLE 接続を受け付け、スマホやWindows,Macを X68000 Z のキーボード、マウス、ゲームパッドとして使用できるようになります。

## 使い始める

1. [リリースページ](https://github.com/yunkya2/MimicZ-Pico/releases) から、Pico W なら `mimic_z_pico_w-<タグ>.uf2`、Pico 2 W なら `mimic_z_pico2_w-<タグ>.uf2` をダウンロードします。
2. Pico の BOOTSEL ボタンを押しながら PC に USB 接続します。
3. BOOTSEL ドライブにダウンロードした UF2 をコピーします。Pico は自動で再起動します。
4. PC に表示された `MIMICZ` ドライブの `config.txt` を開き、必要に応じて設定を変更して上書きします。変更が反映されると Pico が再起動します。
5. Pico を X68000 Z の USB ポートに接続し、[Mimic-X アプリ](https://github.com/kunichiko/MimicX-app)から BLE 機器 `MimicZ-Pico` を選びます。`MIMICNAME` を変更した場合は設定した名前を選びます。

## 設定

`config.txt` には次の項目を指定できます。

* `MIMICPAD`
  * MimicZ-Pico はデフォルトではUSBキーボード、マウスとして動作します。加えてゲームパッドとして動作させる場合にはこの値を `1` に設定してください
  * 通常の USB ゲームパッドと併用した場合に、接続順やポートによってジョイスティック1,2のどちらになるかが変わる場合があります
* `USBID`
  * X68000 Zは、接続されているUSBキーボードのPID,VIDがX68000 Z専用キーボードだった場合のみ、キーボードLED制御コマンドを送出するようになっているようです
  * MimicZ-Pico はデフォルトでは標準の USB キーボードとして動作しますが、この値を `1` にすることでUSBのPID,VIDをX68000 Z専用キーボードのものに変更し、キーボードLED制御に対応するようになります
* `MIMICNAME`
  * BLE 機器名を設定します。デフォルト値は "`MimicZ-Pico`" です
  * 表示可能な ASCII 文字で最大29文字まで指定できます

## 謝辞

MimicZ-Pico は、MimicX (https://kunichiko.ohnaka.jp/products/mimicx) の存在あってのプロジェクトです。
勝手にX68000 Z対応を進めたにも関わらず快くご了承いただき、またアプリへの要望にもご対応いただいたくにちこ氏に深く深く感謝いたします。

## ライセンス

MITライセンス
