# Stipple

Max for Live 版の Stipple を VST3 プラグインとして再実装するプロジェクト。外部 MIDI シーケンサーで鳴らすことを想定し、サイン波・パルス波・ノイズを使ってクリックや短いトーンを作る。

## ビルドとテスト

CMake 3.22 以上、C++17 対応のコンパイラー、Ninja を使う。初回の構成時に JUCE 9.0.6 を取得する。

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

成果物は `build/Stipple_artefacts/Release/VST3/Stipple.vst3` に生成される。ローカルに展開済みの JUCE 9.0.6 を使う場合は、構成時に `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-9.0.6` を指定する。発音と操作子の仕様は [SPEC.md](SPEC.md) を参照。

## 制作者

[m43d4k](https://github.com/m43d4k)
