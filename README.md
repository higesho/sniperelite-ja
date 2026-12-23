# Sniper Elite シリーズ 日本語化プロジェクト

狙撃アクション「Sniper Elite」シリーズを日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/sniperelite-ja/
- ダウンロード: [リリース](https://github.com/higesho/sniperelite-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| [Sniper Elite](https://higesho.github.io/sniperelite-ja/se1/)（スナイパーエリート、2005年） | 公開中 | [SniperElite_JP.zip](https://github.com/higesho/sniperelite-ja/releases/tag/se1-v1.0) |
| [Sniper Elite V2](https://higesho.github.io/sniperelite-ja/v2/)（スナイパーエリートV2、2012年） | 公開中 | [SniperEliteV2_JP.zip](https://github.com/higesho/sniperelite-ja/releases/tag/v2-v1.0) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/se1/dll/` は、Sniper Elite（2005年）の日本語化 DLL（`winmm.dll`）のソースです。Visual Studio 2022 の `build.bat` でビルドします。プログラムの中の位置は固定値で持たず、起動のたびにパターンで探します。

`src/se1/tools/` は、データの読み取り、フォントの切り出し、訳文の変換に使った Python のスクリプトです。

訳文（`text.tsv`、`movies.tsv`）とフォントは入っていないので、ビルドしただけの DLL では日本語になりません。

`src/v2/dll/` は、Sniper Elite V2 の日本語化 DLL（`bin\winmm.dll`）のソースです。`src/v2/tools/` は、文章の取り出し・訳文の変換・試験に使った Python のスクリプトです。こちらも位置はパターンで探し、訳文は入っていません。訳文の入ったファイル（`build/text.bin`）がないと、DLL はビルドできません。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Sniper Elite は Rebellion の作品です。ゲームの画像・文章の権利は原作の権利者にあります。
- Sniper Elite（2005年）の文字の表示には、BIZ UDPゴシック（SIL Open Font License 1.1）を使っています。V2 は、ゲームに元から入っているフォントで表示します。
- DLL は MinHook（BSD 2-Clause License）を使っています。
