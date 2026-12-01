# Stipple

Sine / Pulse / Noise の3音源を備えた、外部 MIDI シーケンサー向けのモノフォニック VST3 シンセサイザー。

## 動作環境

- macOS 15.0 以降
- Apple Silicon（arm64）
- VST3 対応 DAW

## インストール

[GitHub Releases](../../releases) から ZIP ファイルをダウンロードし、展開した `Stipple.vst3` を以下のフォルダに配置する。

`~/Library/Audio/Plug-Ins/VST3/`

## 使用方法

DAW のインストゥルメントトラックに Stipple を読み込む。

全パラメーターはホストからのオートメーションと状態保存に対応する。

## MIDI

発音モードを切り替える。

- Trigger：Note On で発音し、Decay で音の長さを決める。
- Gate：MIDI ノートの長さに従って発音する。

## SOUND

Sine / Pulse / Noise の各音源を独立して調整する。

| Parameter | Description |
| --- | --- |
| Mix | 音源の音量 |
| Attack | 立ち上がり時間 |
| Decay / Release | 減衰時間 |
| Width | パルス幅 |
| Color | ノイズの明暗 |

## PITCH

Sine / Pulse 共通のピッチを調整する。

| Parameter | Description |
| --- | --- |
| Pitch | ピッチ調整（±24 st） |
| Detune | ピッチの微調整（±50 cents） |
| Pitch Env | ピッチエンベロープのオン／オフ |
| Amount | ピッチ変調量（±48 st） |
| Decay | ピッチの減衰時間 |

## ERROR

| Parameter | Description |
| --- | --- |
| Probability | 発音確率（0〜100%） |
| Jitter | 発音タイミングのランダムな遅延（0〜5 ms） |

## OUT

出力音量を調整する。

## トラブルシューティング

macOS によってプラグインの読み込みがブロックされた場合は、以下のコマンドを実行し、DAW で再スキャンする。

```sh
xattr -rd com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Stipple.vst3
```

## ビルドとテスト

### 開発環境

- CMake 3.22 以上
- C++17 対応コンパイラー
- Ninja
- codesign
- JUCE 9.0.6（初回構成時に自動取得）

### ビルド

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### テスト

```sh
ctest --test-dir build --output-on-failure
```

### 成果物

`build/Stipple_artefacts/Release/VST3/Stipple.vst3`

### ローカルの JUCE を使用する場合

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-9.0.6
```

### 配布用 ZIP の生成

```sh
ditto -c -k --keepParent \
  build/Stipple_artefacts/Release/VST3/Stipple.vst3 \
  Stipple-macOS-arm64.zip
```

生成した ZIP ファイルを GitHub Releases にアップロードする。

## 仕様

詳細は [SPEC.md](SPEC.md) を参照。

## 制作者

[m43d4k](https://github.com/m43d4k)
