# AssistantX Japanese

> [!CAUTION]
> **このTweakは、生成AIとの対話によるバイブコーディングで開発しています。コードと文書にAI生成部分があります。**

iOS 5〜7のAssistantXで、Appleが聞き取った日本語から天気と株価を調べるTweakです。登録済みの都市や銘柄を使い、Siriに結果を表示します。

## 動作環境

脱獄済みiOS 5〜7、AssistantX 1.3.1以降、Weather & Stocksが必要です。iPhone 5（iOS 6.1.4）とAssistantX 1.3.2で、Siriからの動作を確認しました。iOS 5とiOS 7（32bit・64bit端末とも）は実機で確認していません。

## 導入

[Releases](https://github.com/shima0625/AssistantX-Japanese/releases)からdebを取得し、端末でインストールしてリスプリングします。

Siriの言語を日本語にし、AssistantXの「Server → Address」を空欄、「Server Options → Use This Device」を「When the Server Fails」に設定します。「Always Answer on This Device」と「Plugins」でWeatherとStocksをオンにします。

「千代田の天気」「明日の東京の天気」「アップルの株価」などと話しかけます。地名は天気アプリ、銘柄は株価アプリに登録したものを使います。Appleへの通信が必要です。

## 動作

AssistantXの天気・株価プラグインを読み込み、日本語の問い合わせ解析と応答文を追加します。元の英語プラグインはパッケージ削除時に復元します。

対応するAssistantXの版は固定していません。本体を更新しても、プラグインの仕組みが同じならそのまま動きます。仕組みが変わって日本語を追加できない場合は、元のプラグインだけを動かします。

元のプラグインは[AssistantX](https://github.com/ObscureMosquito/AssistantX)の作者Requisによるものです。本リポジトリには追加部分のソースを収録しています。

## ビルド

TheosのLinux用iPhoneツールチェーン、iPhoneOS 5.1 SDK（armv7）とiPhoneOS 7.0 SDK（arm64。Xcode 5.0.2に同梱）、Python 3、`dpkg-deb`を使用します。`bash tools/build-japanese.sh`、`python3 tools/package-japanese.py`の順に実行すると、`build/`にdebが生成されます。`python3 tests/test_package.py`でパッケージの復元処理を確認できます。

## ライセンス

独自に追加したコードは[MIT License](LICENSE)です。AssistantX由来の応答文の出典と、部品ごとの適用範囲は[出典とライセンス](THIRD_PARTY_NOTICES.md)に記載しています。DEBにも両文書を同梱します。
