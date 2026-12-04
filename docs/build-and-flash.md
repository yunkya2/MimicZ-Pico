# Pico W / Pico 2 W のビルド

Pico SDK 2.2.0（TinyUSB、CYW43、BTstack を含む）、Arm GCC、CMake 3.24 以降、Ninja、Python 3 を使います。FreeRTOS はリポジトリのサブモジュールです。

```sh
git submodule sync
git submodule update --init --recursive
sh build-firmware.sh
```

| 機種 | 成果物 | SWD ターゲット |
| --- | --- | --- |
| Pico 2 W | `build/mimic_z_pico2_w-<バージョン>.uf2` | `target/rp2350.cfg` |
| Pico W | `build-pico-w/mimic_z_pico_w-<バージョン>.uf2` | `target/rp2040.cfg` |

タグを付けたコミットを変更のない状態でビルドすると、`<バージョン>` にタグ名が入ります。タグのないコミットや変更中の作業ツリーでは `dev-<コミットID>` になります。タグを付けた後は CMake を再実行してください。`sh build-firmware.sh` は毎回 CMake を実行します。

BOOTSEL モードで表示される USB ドライブに、機種に合う UF2 をコピーします。SWD で書き込む場合は同じディレクトリの `mimic_z_pico2_w-<バージョン>.elf` または `mimic_z_pico_w-<バージョン>.elf` を使います。USB ドライブの `config.txt` のコメントにも同じバージョンが表示されます。

Pico W だけをビルドする例です。

```sh
cmake -S . -B build-pico-w -G Ninja -DPICO_BOARD=pico_w
cmake --build build-pico-w
```

自動検出できない環境では `-DPICO_SDK_PATH=/path/to/pico-sdk`、`-DPICO_TOOLCHAIN_PATH=/path/to/toolchain`、`-DCMAKE_MAKE_PROGRAM=/path/to/ninja` を設定します。既存のビルド先を別機種に切り替える場合は `cmake --fresh` を使います。

## ホストテスト

```sh
sh tests/run.sh
```

ホストの C コンパイラで設定の検証・保存と FAT12 上の設定ファイルの読み込みを確認します。

## BLE 診断

`-DML_BLE_TRACE=ON` でビルドすると、BLE MIDI の接続・送受信と USB HID の診断を UART（115200 bps）へ出力します。
