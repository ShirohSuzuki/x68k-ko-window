# sreportHM.win

Ko-Window 用ステータス表示アプリ `sreport.win` のクリーンルーム再構築版です。
eps の 5 桁表示に対応し、HIMEM（ハイメモリ）の空き容量表示を追加しています。

![スクリーンショット](screenshot.png)

## これは何か

オリジナルの `sreport.win`（(c)1994,95 H.Ogasawara(COR.)、小笠原博之様）は
Ko-Window の基本セットに含まれる小さな常駐表示アプリで、eps（イベント処理
速度）とメインメモリ空き、日付・時刻を表示します。ただしソースは
Ko-Window ソースセットに含まれていません。

高クロック環境（PhantomX 等）では eps が 5 桁（10000 以上）になり、
オリジナルの数値文字列化ルーチンの空白埋めループが暴走してメモリを
壊す問題がありました。本版はオリジナルバイナリをディスアセンブルして
動作を読み取り、C 言語で再構築したものです。オリジナルのソースでは
ありません。

## 特徴

- **eps 5 桁表示**：欄を 5 桁に拡大し、空白埋めループの終了条件を
  修正。9999 でクランプせず、そのまま表示します
  （実測例：194.9MHz 環境で 10026eps）。
- **HIMEM 空き容量表示**（`-h1`）：3 行目に `HIMEM127.8/128M` の形式で
  HIMEM 空き／総容量を表示します。表示には後述の WSRVHI.X ローダーが
  提供する情報ブロックが必要です。ローダー無しの通常サーバでは
  `HIMEM -` と表示し、落ちません。
- **オリジナルのデザイン・挙動を再現**：WindowSimpleOpen、影付き枠線、
  イベント属性、ウィンドウムーブ／リサイズ、スクリーンセーバー
  （無操作時のコントラスト減光と、マウス／キー操作での復帰）。
- ウィンドウ幅は eps 5 桁分だけオリジナルより半角 1 文字分広い
  15 文字分です。

## 表示内容

```
10026eps/10526K     ← eps 平均（8 サンプル）／メインメモリ空き KB
12/31 23:59:59      ← 日付／時刻
HIMEM127.8/128M     ← HIMEM 空き／総容量（-h1 指定時のみ）
```

## 使い方

`wsrv.rc` の ExecCommand に書いてください。

```
ExecCommand	sreportHM.win -f10 -x724 -y0
ExecCommand	sreportHM.win -f10 -h1 -x724 -y0
```

### オプション

| オプション | 意味 | 既定値 |
|---|---|---|
| `-x<数値>` | ウィンドウ X 位置 | 30 |
| `-y<数値>` | ウィンドウ Y 位置 | 30 |
| `-f<数値>` | フォントサイズ（ドット）。`-f10` で 10 ドット | 12 |
| `-a<数値>` | 表示アトリビュート | 9 |
| `-h0` / `-h1` | HIMEM 行の非表示（2 行）／表示（3 行） | `-h0` |
| `-s<秒>` | スクリーンセーバー減光までの無操作時間（秒） | 900（15 分） |

ファイル名 `sreportHM.win` は 9 文字あるため、Human68k 標準の 8.3 形式では
収まりません。TwentyOne 等のロングファイル名対応環境で使ってください。
8.3 環境では `srepHM.win` 等にリネームしてください。

## HIMEM 表示について

HIMEM 行は、Ko-Window サーバ（WSRV.X）を HIMEM 上で実行するローダー
WSRVHI.X が提供する情報ブロック（INTVCG $21 経由で取得）を読みます。
WSRVHI.X 無しでもアプリ自体は動作し、HIMEM 行は `HIMEM -` になります。

## ビルド

モダンなクロスコンパイル環境でビルドできます。

- ツールチェーン：m68k-xelf-gcc（elf2x68k 系、gcc 13.5.0 で確認）
- 依存：Ko-Window 開発セットのヘッダ（wlib.h 等）とライブラリ
  （wlib / corlib / parts / winop / si_lib / kuplib / mfiolib /
  mstrlib / supalib / mm_alib）。これらは Ko-Window ソースセット
  （Vector: kow142s.lzh）から再構築したものを使用しました。
- 注意：m68k-xelf の libgcc の乗除算（`__mulsi3` / `__divsi3` 等）は
  FPACK 命令のため、FLOAT 常駐の無い環境では誤動作します。
  ソフトウェア乗除算で上書きするか、FLOAT を常駐させてください。

概略のコマンド（パスは環境に合わせて読み替えてください）：

```sh
m68k-xelf-gcc -m68000 -Os -fomit-frame-pointer -ffunction-sections \
  -fdata-sections -std=gnu89 -fcommon -fno-builtin \
  -finput-charset=CP932 -fexec-charset=CP932 -DXC -DSUP=1 -DX30=0 \
  -I<compat> -I<kowin-dev>/include -include stdio.h -include iocslib.h \
  -c sreportHM.c -o sreportHM.o
m68k-xelf-gcc -m68000 -nostdlib -Wl,-e,_main,--gc-sections \
  -o sreportHM.elf sreportHM.o support.o <libs> <libs> <libgcc>
python3 elf2x68k.py -s -o sreportHM.win sreportHM.elf
```

同梱の `sreportHM.win` は 3,976 バイトです。

## 検証状況

- ユーザーの XEiJ 0.26.12.08（ACE、MC68000）で確認済み：
  eps 5 桁表示（10026）、ウィンドウムーブ、デザイン、
  `-h0` / `-h1` 切替、スクリーンセーバー暗転からの復帰。
- 実機（PhantomX）での確認は未了です。

## 謝辞

- オリジナル `sreport.win` 作者：小笠原博之様（(c)1994,95 H.Ogasawara(COR.)）。
  再構築にあたり感謝いたします。
- Ko-Window 作者の皆様にも感謝いたします。

本プログラムはオリジナルバイナリのディスアセンブルに基づく独立した
再構築であり、オリジナルのソースや作者とは関係ありません。

## ライセンス

自由に使用できます。無保証です。
