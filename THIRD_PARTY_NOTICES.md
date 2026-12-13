# 出典とライセンスの適用範囲

## この追加パッケージ

`src/`、`tools/`、独自のテストコードは、shima0625による追加実装です。[MIT License](LICENSE)を適用します。

`locales/Weather.strings`と`locales/Stocks.strings`の日本語応答文は、AssistantXの英語応答文を基に作成しています。`tests/format-reference.json`は、その応答キーと書式引数の互換性を確認するための情報です。これらの元になったAssistantXの表現に対し、本プロジェクトがMITによる利用許諾を付与するものではありません。

## AssistantX

- 作者：Requis（ObscureMosquito）
- ソース：[ObscureMosquito/AssistantX](https://github.com/ObscureMosquito/AssistantX)
- 参照コミット：`d799155b6f09c68bb3243fd47a712010d6c20b2b`
- 応答文の出典：`Plugins/Weather/en.lproj/Localizable.strings`、`Plugins/Stocks/en.lproj/Localizable.strings`

元リポジトリのREADME、プラグインのソース、ライセンスファイルを確認した範囲では、天気・株価プラグインと応答文に対するライセンスの指定はありません。元の著作物の権利は各権利者に帰属します。

## 元リポジトリの第三者部品

元のREADMEの「Licenses」は、次の部品を対象としています。

| 部品 | ライセンス | 元リポジトリの本文 |
| --- | --- | --- |
| NVIDIA parakeet-tdt_ctc-110m由来の`en.axm` | CC-BY-4.0 | `layout/var/mobile/Library/Application Support/AssistantX/ASR/MODEL-LICENSE.txt` |
| Speex | BSD形式のライセンス | `AssistantdX/Vendor/speex/COPYING` |
| Skyglow File Picker | GPLv3 | `AssistantX-Settings/Vendor/SFPFilePicker/LICENSE` |

この追加パッケージは、端末に導入されたAssistantXを実行時に読み込みます。上記3部品のソースやバイナリは、このリポジトリおよびDEBの収録物には該当しません。各部品のライセンスを、この追加実装全体のライセンスとして転記する対象ではありません。
