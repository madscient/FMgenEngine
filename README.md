# FmGenEngine

**fmgen** ([cisc](mailto:cisc@retropc.net), 1998-2003) をコアとした、
**FmEngineApi** ([仕様](https://github.com/madscient/FMEngineTest/blob/main/docs/FmEngineApi.md))
に準拠する Windows 向け FM 音源エンジン DLL。

ライセンス: FmGenEngine 独自コード (`src/`) は
**MIT License** ([`LICENSE`](./LICENSE))。サブモジュールの fmgen
(`extern/fmgen/`) は別ライセンスで、ビルドした DLL にはその条件も掛かる。
詳細は「ライセンス」節を参照。

## 概要

FmEngineApi は、FM 音源エンジンの DLL に共通の C インターフェース。
[YMEngine](https://github.com/madscient/YMEngine) (ymfm 版) などの互換エンジンと
同じヘッダ (`FmEngineApi.h`) を使い、DLL の中身を fmgen にしたものが本プロジェクト。
仕様の同じ版に準拠するエンジンどうしは、アプリケーションがリンクする DLL を
差し替えるだけで切り替えられる (対応チップの範囲内であれば再コンパイルも不要)。

チップ・部位・外部メモリは、どれも名前の文字列で指定する。部位と外部メモリを番号
(`FmPart` / `FmMemoryType`) で指定するヘッダでビルドしたアプリケーションは、
この DLL と組み合わせられない (DLL が番号を文字列のポインタとして読む)。

波形生成 (`FmEngine_Generate`) とオーディオ出力は分離されており、
DLL 側には特定のオーディオ API (WASAPI 等) への依存がない。
アプリケーション側のオーディオコールバックから `FmEngine_Generate` を
呼び出すことで任意のオーディオバックエンドと組み合わせられる。

## 対応チップ

| チップ名 (`FmEngine_AddChip` の `name`) | チップ | fmgen クラス | 備考 |
|---|---|---|---|
| `"OPN"`   | YM2203 (OPN)   | `FM::OPN`    | FM3ch + SSG3ch |
| `"OPNA"`  | YM2608 (OPNA)  | `FM::OPNA`   | FM6ch + SSG3ch + ADPCM-B + リズム(WAV) |
| `"OPNB"`  | YM2610 (OPNB)  | `FM::OPNB`   | FM4ch + SSG3ch + ADPCM-A/B |
| `"OPNBB"` | YM2610B (OPNBB)| `FM::OPNBB`  | FM6ch + SSG3ch + ADPCM-A/B ★追加実装 |
| `"OPN2"`  | YM2612 (OPN2)  | `FM::OPN2`   | FM6ch + DACチャンネル。YM2612 の DAC が小さい音に加える歪みも出す ★追加実装 |
| `"OPN2C"` | YM3438 (OPN2C) | `FM::OPN2C`  | `OPN2` と同じ構成で、小さい音の歪みが無い ★追加実装 |
| `"OPM"`   | YM2151 (OPM)   | `FM::OPM`    | FM8ch |
| `"OPP"`   | YM2164 (OPP)   | `FM::OPP`    | FM8ch ★追加実装 |
| `"OPZ"`   | YM2414 (OPZ)   | `FM::OPZ`    | FM8ch ★追加実装 |
| `"SSG"`   | YM2149 (SSG)   | `::PSG`      | fmgen 同梱の PSG クラス |

上記以外の名前を渡すと `FmEngine_AddChip` は `FM_ERR_UNKNOWN_CHIP` を返す。

## ファイル構成

```
FmGenEngine/
├── CMakeLists.txt
├── cmake/
│   └── CheckApiHeader.cmake  FmEngineApi.h と .def の検査 (configure 時に走る)
├── extern/
│   └── fmgen/              fmgen 0.08 (cisc) の改変版 (サブモジュール)
└── src/
    ├── FmGenChip.h         fmgenチップラッパー (OPN/OPNA/OPNB/OPNBB/OPN2/OPN2C/OPM/OPP/OPZ)
    ├── FmGenExtChip.h      fmgen PSG (SSG) ラッパー
    ├── Resampler.h         チップ本来のレートから出力のレートへの変換
    ├── FmEngine.h          複数チップ管理・SPSCキュー・ゲイン
    ├── FmEngineApi.h       DLL公開 C ABI 宣言 (FmEngineApi の正本の写し)
    ├── FmGenEngine.cpp     DLL公開 C ABI 実装
    ├── FmGenEngine.def
    └── FmGenEngine.rc
```

`src/FmEngineApi.h` は、[FMEngineTest](https://github.com/madscient/FMEngineTest) の
`include/FmEngineApi.h` (正本) の写しで、変更していない。アプリケーションはこの
ヘッダを include する。直接編集すると configure で止まる。

## fmgen ソースについて

fmgen 0.08 は cisc 氏が制作した FM 音源エミュレータライブラリ。配布元:

> http://retropc.net/cisc/m88/

FmGenEngine は、これに修正と追加実装 (OPN2 / OPN2C / OPNBB など) を加えた
[fmgen-fix](https://github.com/madscient/fmgen-fix) を、`extern/fmgen/` のサブモジュールとして使う。
fmgen 0.08 からの変更の一覧は、そのリポジトリの
[`doc/CHANGES.md`](https://github.com/madscient/fmgen-fix/blob/main/doc/CHANGES.md) にある。

## ライセンス

| コンポーネント | パス | ライセンス |
|---|---|---|
| FmGenEngine 独自コード | `src/` | **MIT** ([`LICENSE`](./LICENSE) 参照) |
| fmgen (追加実装を含む) | `extern/fmgen/` (サブモジュール) | cisc 氏の fmgen の利用条件 ([原文](https://github.com/madscient/fmgen-fix/blob/main/readme.txt)、Shift_JIS) |

`src/` には、YMEngine (MIT License) から流用・改変した部分を含む。
`src/FmEngineApi.h` は FMEngineTest (MIT License、Copyright (c) 2026 MadScient) の
`include/FmEngineApi.h` の写しで、変更していない。

ビルドした `FmGenEngine.dll` は fmgen を含むので、DLL を配布するとき、または
アプリケーションに同梱するときは、MIT License に加えて fmgen の利用条件が掛かる:

- 由来 (fmgen、Copyright (C) cisc 1998, 2003) を明記すること
- フリーソフトとして配布すること
- 商用ソフト (シェアウェアを含む) に組み込むときは、事前に fmgen の作者の合意を
  得ること

fmgen のソースコードを配布するときの条件は、[fmgen-fix](https://github.com/madscient/fmgen-fix) の README を参照。

## セットアップ

```bash
git clone --recurse-submodules https://github.com/madscient/FMgenEngine
cd FMgenEngine

# --recurse-submodules を付けずに clone したとき
git submodule update --init
```

## ビルド (Visual Studio 2022)

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# 成果物
#   build/bin/Release/FmGenEngine.dll
#   build/lib/Release/FmGenEngine.lib   (インポートライブラリ)
```

## DLL の使い方

### ほかの互換エンジンとの切り替え

ヘッダ (`FmEngineApi.h`) と関数は共通で、DLL とインポートライブラリの名前が
エンジンごとに違う。

| | FmGenEngine (fmgen) | 例: YMEngine (ymfm) |
|---|---|---|
| DLL | `FmGenEngine.dll` | `YMFMEngine.dll` |
| インポートライブラリ | `FmGenEngine.lib` | `YMFMEngine.lib` |

エクスポートするのは、仕様の必須の 12 関数と、任意の 8 関数のすべて (部位ごとの
ゲインの 4 関数、外部メモリの 3 関数、`FmEngine_SetMemoryEx`)。

チップは文字列で指定する。対応チップ一覧は `FmEngine_Inquiry` /
`FmEngine_GetSupportedChip` で実行時に取得できる。

```c
#include "FmEngineApi.h"
#pragma comment(lib, "FmGenEngine.lib")

FmEngineHandle eng = FmEngine_Create(48000);

// 対応チップ一覧を取得
uint32_t n = FmEngine_Inquiry(eng);
for (uint32_t i = 0; i < n; ++i)
    printf("%s ", FmEngine_GetSupportedChip(eng, i));
// → OPN OPNA OPNB OPNBB OPN2 OPN2C OPM OPP OPZ SSG

// チップを文字列で追加
uint32_t opnaId;
FmEngine_AddChip(eng, "OPNA", 7987200, &opnaId);  // マスタークロック (Hz)。必ず指定する
FmEngine_SetGain(eng, opnaId, 1.0f, 1.0f);

// レジスタ書き込み (任意スレッドから可)
FmEngine_Write(eng, opnaId, 0xB4, 0xC0, 0);   // port=0
FmEngine_Write(eng, opnaId, 0x28, 0xF0, 0);   // key on

// オーディオコールバック内で呼び出す
float out_l[512], out_r[512];
FmEngine_Generate(eng, out_l, out_r, 512);

FmEngine_Destroy(eng);
```

### OPNA リズム音源

fmgen の OPNA はリズム音源を WAV ファイル
(`2608_BD.WAV` / `2608_SD.WAV` / `2608_TOP.WAV` / `2608_HH.WAV` /
`2608_TOM.WAV` / `2608_RIM.WAV`、またはまとめて `2608_RYM.WAV`)
から読み込む設計になっている。

`FmEngine_AddChip(eng, "OPNA", ...)` を呼んだ時点で、
**`FmGenEngine.dll` と同じフォルダにある WAV ファイルを自動的にロード**する。
アプリ側での明示的な操作は不要。
WAV ファイルが存在しない場合はリズムチャンネルが無音になるだけで、
FM / SSG / ADPCM-B チャンネルの動作には影響しない。

### 外部メモリ (ADPCM)

ADPCM を持つチップのメモリには、アプリケーションが用意したブロックを割り当てる。
割り当てはオーディオストリームを始める前に行う (スレッドセーフではない)。

外部メモリは名前の文字列で指定する (大文字小文字を区別する)。

| 名前 | チップ | 内容 |
|---|---|---|
| `ADPCM_B`         | OPNA | ADPCM-B の ROM/RAM 選択ビットが RAM のときにアクセスするメモリ |
| `ADPCM_B_ROMMODE` | OPNA | ADPCM-B の ROM/RAM 選択ビットが ROM のときにアクセスするメモリ |
| `ADPCM_A`         | OPNB, OPNBB | ADPCM-A のメモリ |
| `ADPCM_B`         | OPNB, OPNBB | ADPCM-B のメモリ |

OPN・OPN2・OPN2C・OPM・OPP・OPZ・SSG は外部メモリを持たない。OPNA のリズム音の内蔵 ROM
(FmEngineApi の仕様の `RHYTHM`) も持たない。リズムは WAV ファイルから鳴らすため
(「OPNA リズム音源」を参照)。

チップが持つ外部メモリは、`FmEngine_GetMemoryCount` / `FmEngine_GetMemoryName` で
列挙できる。列挙した名前は、どれも `FmEngine_SetMemory` と `FmEngine_SetMemoryEx` に
渡せる。

```c
uint32_t n = FmEngine_GetMemoryCount(eng, opnaId);
for (uint32_t i = 0; i < n; ++i)
    printf("%s ", FmEngine_GetMemoryName(eng, opnaId, i));
// → ADPCM_B ADPCM_B_ROMMODE
```

OPNA は、ROM/RAM 選択ビット (port1 の `0x01` の bit0) で、ROM モードと RAM モードの
別々のメモリにアクセスする。ROM モードで鳴らすデータは `ADPCM_B_ROMMODE` に
割り当てる。`ADPCM_B` に割り当てたデータは RAM モードでだけ読まれる。

割り当ての無い番地を読むと 0 で、書き込みは捨てる。何もつながっていない状態から
始まるので、OPNA にレジスタ経由で ADPCM-B のデータを転送して鳴らすには、先に RAM を
割り当てておく (`FmEngine_SetMemoryEx` の `FM_ACCESS_RAM`、または `ADPCM_B` への
`FmEngine_SetMemory`)。

#### FmEngine_SetMemoryEx

```c
// OPNA: RAM モードのメモリに 256KB の RAM、ROM モードのメモリに ROM イメージ
static uint8_t ram[0x40000];
FmEngine_SetMemoryEx(eng, opnaId, "ADPCM_B", 0, ram, sizeof ram, FM_ACCESS_RAM);
FmEngine_SetMemoryEx(eng, opnaId, "ADPCM_B_ROMMODE", 0, rom, romSize, FM_ACCESS_ROM);
```

- `[base, base + size)` に `data` を割り当てる。番地 `base + i` のバイトが `data[i]`。
  範囲が重ならなければ、1つのメモリに複数のブロックを並べられる。
- ブロックは複製せずに参照する。割り当てを外すか `FmEngine_Destroy` が戻るまで
  解放しないこと。
- `FM_ACCESS_RAM` のブロックには、チップの書き込み (レジスタ経由の転送) をその場で
  書く。`FM_ACCESS_ROM` のブロックへの書き込みは捨てる。
- ROM/RAM 選択ビットが ROM の間にレジスタ経由で転送したデータは、
  `ADPCM_B_ROMMODE` に書く。
- `data` に `NULL` を渡すと、`[base, base + size)` と重なるブロックをすべて外す
  (`access` は見ない)。
- 未知の `chip_id`、チップが持たないメモリの名前、`memory` が `NULL`、`size` が 0、
  `base + size` が 2^32 を越える、既存のブロックと範囲が重なる、未知の `access` の
  ときは `FM_ERR_INVALID_ARG` を返す。

#### FmEngine_SetMemory

```c
FmEngine_SetMemory(eng, opnbId, "ADPCM_A", adpcmaRom, adpcmaSize);
FmEngine_SetMemory(eng, opnbId, "ADPCM_B", adpcmbRom, adpcmbSize);
```

`FmEngine_SetMemory` は、`memory` のメモリを `[0, size)` の `data` だけにする
(それまでのブロックは外れる)。DLL は `data` に書き込まない。

- OPNA の `ADPCM_B` は DLL の内部に写す。チップの書き込みは写しに入る。
- それ以外 (OPNA の `ADPCM_B_ROMMODE`、OPNB / OPNBB の `ADPCM_A` と `ADPCM_B`) は
  `data` を参照し、チップの書き込みは捨てる。割り当てを外すか `FmEngine_Destroy` が
  戻るまで解放しないこと。
- 未知の `chip_id`、チップが持たないメモリの名前、`memory` が `NULL`、`data` が
  `NULL`、`size` が 0 のときは `FM_ERR_INVALID_ARG` を返す。

#### 書き込みが反映される時点

`FmEngine_Write` の書き込みは、次の `FmEngine_Generate` の中でチップに反映される。
チップがレジスタ経由の転送でメモリに書いた値は、その `FmEngine_Generate` が戻った
時点で `FM_ACCESS_RAM` のブロックに入っている。DLL がブロックを読み書きするのは
`FmEngine_Generate` の実行中だけ。

#### 番地とバイトの並び

1番地が1バイトで、どのモードもチップが読み書きするバイトを番地順に並べる。
チップの番地レジスタ (開始・終了番地など) の単位と、番地の範囲は次のとおり。

| チップ・モード | 番地レジスタの単位 | 番地の範囲 |
|---|---|---|
| OPNA の RAM モード x1 (port1 `0x01` の bit1=0) | 4 バイト | 256KB (`0x00000`〜`0x3FFFF`) |
| OPNA の RAM モード x8 (bit1=1) | 32 バイト | 256KB (`0x00000`〜`0x3FFFF`) |
| OPNA の ROM モード (bit0=1) | 32 バイト (bit1 によらない) | 256KB (`0x00000`〜`0x3FFFF`) |
| OPNB, OPNBB の ADPCM-A / ADPCM-B | 256 バイト | 16MB |

OPNA の番地は 256KB の終わりで先頭に折り返す。それより後ろに割り当てたブロックは
読まれない。

実機の x1 は、256K×1 ビットの D-RAM を番地の上位で最大 8 個まで切り替え、1 ビット
ずつ順に読み書きする。x8 は 8 個を並列に、8 ビットのデータバスとして読み書きする。
D-RAM 上のビットの置き方は x1 と x8 で異なるが、DLL はどちらのモードでもメモリを
チップが読み書きするバイトの並びとして扱う。x1 で書いたデータを x8 で読むと、実機
とは違う値になる。

### 部位ごとのゲイン

OPN / OPNA / OPNB / OPNBB は、FM 部と SSG 部を足し合わせて出力する。実機では
FM と SSG を別々の端子から出してボード上の回路でミックスするため、音量バランスは
機種によって異なる。`FmEngine_SetPartGain` で部位ごとにゲインを設定できる。

部位は名前の文字列で指定する (大文字小文字を区別する)。

```c
FmEngine_SetPartGain(eng, opnaId, "SSG", 0.5f, 0.5f);  // SSG を -6 dB
```

| 部位の名前 | 対象チップ | 内容 | 既定値 |
|---|---|---|---|
| `FM`  | OPN, OPNA, OPNB, OPNBB | FM 部 (ADPCM・リズムを含む) | 1.0 |
| `SSG` | OPN, OPNA, OPNB, OPNBB | SSG 部 | 1.0 |

実際に掛かるゲインは、`FmEngine_SetGain` で設定したチップ全体のゲインと部位の
ゲインの積。既定値 (1.0) では、FM 部と SSG 部を fmgen 本来のバランスで足し合わせる。

OPN2・OPN2C・OPM・OPP・OPZ・SSG は部位を持たないので、`FmEngine_SetGain` を使う。未知の `chip_id`、
チップが持たない部位の名前、`NULL` を指定すると `FM_ERR_INVALID_ARG` を返す。

チップが持つ部位は `FmEngine_GetPartCount` / `FmEngine_GetPartName` で列挙できる。
部位を持たないチップでは 0 個。

```c
uint32_t n = FmEngine_GetPartCount(eng, opnaId);
for (uint32_t i = 0; i < n; ++i) {
    const char* part = FmEngine_GetPartName(eng, opnaId, i);
    float l, r;
    FmEngine_GetPartGain(eng, opnaId, part, &l, &r);
    printf("%s: L=%.2f R=%.2f\n", part, l, r);
}
// → FM: L=1.00 R=1.00
//   SSG: L=1.00 R=1.00
```

### ネイティブサンプルレート

`FmEngine_GetNativeRate` は FM 部のサンプルレート (Hz、端数切り捨て) を返す。
OPN / OPNA では prescale レジスタ (port 0 の `0x2D`〜`0x2F`) の書き込みで
変わる。レジスタ書き込みは `FmEngine_Generate` の中で適用されるので、値が
変わるのはその後になる。

| チップ | リセット時 / `0x2D` | `0x2E` | `0x2F` |
|---|---|---|---|
| OPN         | clock / 72  | clock / 36 | clock / 24 |
| OPNA        | clock / 144 | clock / 72 | clock / 48 |
| OPNB, OPNBB, OPN2, OPN2C | clock / 144 | 変わらない | 変わらない |
| OPM, OPP, OPZ | clock / 64 | — | — |
| SSG         | clock / 16  | — | — |

SSG は FM 部を持たないので、トーンのカウンタが進むレートを返す
(トーン周波数 = このレート / (2 × TP) = clock / (32 × TP))。

FM 部 (ADPCM・リズムを含む) は、このレートで合成してから、直線補間で出力のサンプルレートに変換する。
音程は出力のサンプルレートによらない。直線補間なので、高い音は少し小さくなる (OPM の 3.58 MHz で、
10 kHz が約 −0.9 dB、15 kHz が約 −2.1 dB)。このレートと出力のサンプルレートが同じなら、変換しない。
SSG は、出力のサンプルレートで直接合成する。

チップのタイマーは、`FmEngine_Generate` の中で合成と一緒に進む。CSM のキーオンも、その中で起きる。

## クロック

`FmEngine_AddChip` の `clock` には、チップに入れるマスタークロック (Hz) を必ず
指定する。DLL は既定のクロックを持たず、0 を渡すと `FM_ERR_INVALID_ARG` を返す。
同じチップでも機種によってクロックが異なり、F-Number やトーン周期などの
レジスタ値はクロックを前提に計算するため。

SSG の `clock` は YM2149 のマスタークロックで、SEL 端子を Low (クロック÷2) に
した扱いになる。トーン周波数は clock / (32 × TP) で、clock = 3,579,545 Hz なら
1,789,772 Hz の AY-3-8910 と同じ音程になる。
