# x68k-ko-window

X68000 の Ko-Window 関連ツール集です。

Ko-Window 本体や既存アプリの再配布ではなく、新規に実装・再構築した
ツールと、そのソース・ドキュメントを置いています。

## 内容

| ディレクトリ | 内容 | 状態 |
|---|---|---|
| [`sreporthm/`](sreporthm/) | sreportHM.win — eps 5 桁表示・HIMEM 空き容量表示対応のステータス表示アプリ | 公開 |
| [`wsrvhi/`](wsrvhi/) | WSRVHI.X — Ko-Window サーバを HIMEM 上で実行するローダー | 開発中・未公開 |
| [`winhi/`](winhi/) | WINHI.X — Ko-Window アプリ（.win）を HIMEM 上で実行するローダー | 開発中・未公開 |

## sreportHM.win

オリジナルの `sreport.win`（小笠原博之様）をクリーンルーム再構築した
ステータス表示アプリです。高クロック環境で eps が 5 桁になっても
表示でき、`-h1` で HIMEM の空き容量も表示します。

詳しくは [`sreporthm/README.md`](sreporthm/README.md) を見てください。

## HIMEM 関連（開発中）

PhantomX の HIMEM（ハイメモリ）を Ko-Window で使うためのローダーを
開発中です。サーバ（WSRV.X）を HIMEM 上で実行する WSRVHI.X と、
アプリ（.win）を HIMEM 上で実行する WINHI.X があります。

現時点では未解決の問題が残っているため、バイナリはまだ公開して
いません。安定したらこのリポジトリで公開します。

## 謝辞

- Ko-Window 作者の皆様（小林忠司様、小笠原博之様ほか）に感謝いたします。
- オリジナル `sreport.win` 作者：小笠原博之様。
- Ko-BASIC 作者：中谷秀洋様。

本リポジトリのプログラムは、仕様調査やディスアセンブルに基づく
独立した実装・再構築であり、オリジナルのソースや作者とは
関係ありません。

## ライセンス

自由に使用できます。無保証です。
