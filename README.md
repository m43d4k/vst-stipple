# Stipple

MIDI ノートからクリックや短いトーンを作るモノフォニックの VST3 シンセサイザー。Max for Live 版の Stipple と同じく、Sine / Pulse / Noise の3音源を組み合わせて音を作る。

## 使用方法

1. [ビルド手順](#ビルドとテスト)で生成した `Stipple.vst3` を、ホストが読み込む VST3 フォルダにコピーする。macOS のユーザー用フォルダは `~/Library/Audio/Plug-Ins/VST3`。
2. VST3 対応ホストの MIDI トラックに Stipple をインストゥルメントとして追加する。
3. MIDI クリップ、鍵盤、外部 MIDI シーケンサーなどからノートを送る。ノート番号とベロシティで音程と発音の強さを調整する。

20項目のパラメーターはホストからオートメーションでき、プロジェクトとともに保存・復元される。Max for Live 版から移行する場合は、VST3 版を新しいインスタンスとして追加し、設定値を移す。

## MIDI

`Mode` で発音モードを切り替える。

- **Trigger** は Note On で発音する。音の長さは各音源の `Decay` で決まる。
- **Gate** はノートを押している間に発音し、最後のノートを離すと `Release` で減衰する。発音対象のノートが重なった場合は、押されているうち最後に入力されたノートの音程とベロシティを使う。

## SOUND

Sine / Pulse / Noise ごとに音量とエンベロープを調整する。

| パラメーター | 説明 |
| --- | --- |
| Mix | 各音源の音量 |
| Attack | 各音源の立ち上がり時間 |
| Decay / Release | Trigger では発音開始後、Gate ではノートを離した後の減衰時間 |
| Width | Pulse のパルス幅 |
| Color | Noise の明暗。中央で白色ノイズになり、値を下げると低域寄り、上げると高域寄りになる |

## PITCH

Sine と Pulse に共通のピッチを調整する。

| パラメーター | 説明 |
| --- | --- |
| Pitch | 基準ピッチの調整（±24 st） |
| Detune | ピッチの微調整（±50 cents） |
| Pitch Env | ピッチエンベロープのオン／オフ |
| Amount | 発音開始時のピッチ変調量（±48 st） |
| Decay | ピッチ変調が初期量の1%まで減衰する時間 |

## ERROR

| パラメーター | 説明 |
| --- | --- |
| Probability | Note On ごとの発音確率（0〜100%） |
| Jitter | 発音タイミングに加えるランダムな遅延の上限（0〜5 ms）。Gate ではノートの長さを保つ |

## OUT

`Output` で全体の音量を調整する。ステレオ出力の左右には同じ信号を送る。

## ビルドとテスト

CMake 3.22 以上、C++17 対応のコンパイラー、Ninja を使う。macOS でのビルドには `codesign` も必要。初回の構成時に JUCE 9.0.6 を取得する。

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

成果物は `build/Stipple_artefacts/Release/VST3/Stipple.vst3` に生成される。展開済みの JUCE 9.0.6 を使う場合は、構成時に `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-9.0.6` を指定する。

## 仕様

発音の挙動、パラメーターの初期値、ホスト連携の詳細は [SPEC.md](SPEC.md) を参照。

## 制作者

[m43d4k](https://github.com/m43d4k)
