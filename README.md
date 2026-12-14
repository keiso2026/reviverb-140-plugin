# ReviVerb 140 ― プレートリバーブ

JUCE 8 で作った、ビンテージなプレートリバーブを目指したエフェクトプラグインです。

## このプラグインについて

- **名前**: ReviVerb 140（メーカー名: keiso、プラグインコード: SPlt）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## プレートリバーブの原理

クラシックなプレートリバーブは、バネで吊った約 2m × 1m の鋼板を入力トランスデューサーで振動させ、2つのピックアップで拾うリバーブです。残響は最初から密度が高く、ホール系のような「初期反射と後期残響の分かれ」がありません。残響時間はフェルト製ダンパーパッドと鋼板の距離で変えます（実機で約 0.8〜5 秒）。本プラグインではこのダンパー操作を **Decay** ノブ1本に対応させています。

## アルゴリズムについて（出典）

タンクのトポロジーは、プレートリバーブの標準的な設計として知られる Dattorro 型を採用しています。

- J. Dattorro, "Effect Design, Part 1: Reverberator and Other Filters", *Journal of the Audio Engineering Society*, Vol. 45, Issue 9, pp. 660-684, September 1997.

実装はこの論文で公開されたトポロジーをもとに独自に書いたもので、論文の文章・図・コードを転載したものではありません。

## 商標について

本プラグインは、ビンテージなプレートリバーブに着想を得た**独自の作品**です。特定のメーカーと提携・公認の関係はなく、そのメーカーの製品でもありません。

## パラメーター

全パラメーターとも DAW からオートメーションできます。変更時は全てスムージングされ、鳴らしながら動かしてもジッパーノイズやクリックは出ません。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| ON/OFF | ON / OFF | ON | OFF のときはバイパス（ドライがそのまま出ます）。切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けるので、ON に戻した瞬間から残響が生きています |
| Pre-Delay | 0〜200 ms | 20 ms | リバーブが始まるまでの遅れ |
| Decay | 0.3〜6.0 秒（対数） | 2.0 秒 | 残響時間。実機のダンパーパッド相当のメインコントロール |
| Damping | 2〜16 kHz | 8 kHz | 高域の減衰の速さ。下げると暗くヴィンテージ寄り、長く残すと自然に暗くなります |
| Low Cut | 20〜500 Hz | 80 Hz | 入力側のローカット。残響の濁り防止 |
| High Cut | 4〜20 kHz | 18 kHz | 出力側のハイカット |
| Bass Decay | 0.5〜1.5 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス。センドでの使用を前提に初期値は 100 %（v1.0.0 では 30 % でした。すでに保存済みのプロジェクトの設定は変わりません） |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| Preset | 下表の10種 | Init | 選んだときにだけ各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | 全パラメーターを初期値にリセット |  |
| Vocal Plate | Decay 2.4 秒 / Pre-Delay 35 ms / Damping 9 kHz | 定番の歌プレート |
| Snare Plate | Decay 1.4 秒 / Pre-Delay 5 ms / Damping 12 kHz | 明るく短く |
| Long Plate | Decay 4.5 秒 / Pre-Delay 50 ms / Damping 6 kHz | バラード用 |
| Dark Vintage | Decay 2.8 秒 / High Cut 8 kHz / Damping 4 kHz | 落ち着いた質感 |
| Short Plate | Decay 0.8 秒 / Pre-Delay 8 ms / Damping 12 kHz / Low Cut 120 Hz | タイトな短いプレート（ドラム・パーカッション向け） |
| Bright Air | Decay 1.8 秒 / Pre-Delay 25 ms / Damping 14 kHz / High Cut 20 kHz | 明るく軽い（アコギ・鍵盤向け） |
| Warm Vocal | Decay 3.0 秒 / Pre-Delay 40 ms / Damping 6 kHz / High Cut 10 kHz / Bass Decay 1.2 倍 | Vocal Plate の温かい版 |
| Huge Plate | Decay 6.0 秒 / Pre-Delay 60 ms / Damping 5 kHz / Bass Decay 1.3 倍 | 一番長い尾 |
| Lo-Fi Plate | Decay 2.0 秒 / Pre-Delay 15 ms / Damping 3 kHz / Low Cut 200 Hz / High Cut 6 kHz / Width 70 % | 暗く狭い、ビンテージ寄り |

- Short Plate 以降の5種は 2026-12-04 に追加したものです（全10種）。表に書かれていないパラメーターは変更されません（Init のみ全パラメーターを初期値にリセットします）。Mix / Output は Init 以外のプリセットでは変更されません。

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたとき、または表示中の Preset をもう一度選んだときに値が再設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。
- プリセット切り替え時は、音が一瞬で切り替わらないようウェット音が短くフェードします（50msで下がって50msで戻る）。

## ユーザープリセット（v1.1〜）

- Preset メニューの「Save User Preset...」から、今の設定に名前を付けて保存できます。保存したものは同じメニュー内に区切り線の下へ「User: 名前」と表示され、選ぶだけで呼び出せます。ユーザープリセットを選んでいる間は「Delete User Preset」で削除できます。
- 保存されるのは Preset の選択状態を除く全パラメーターです。
- ファイルはアプリケーションデータフォルダ内の `keiso/ReviVerb 140/User Presets` に1プリセット1ファイル（JSON）で保存されるので、DAW を再起動しても残ります。

## A/B 比較（v1.1〜）

- Preset メニューの右にある **A / B** ボタンで、2つの設定を見比べられます。
- 編集中の設定は、いま選んでいる側に自動で保持されます。もう一方のボタンを押すと、その側に保持された設定に戻ります。まだ何も入っていない側は、最初は今の設定のコピーから始まります。
- A と B の間にある **>** ボタンを押すと、A の内容を B にコピーできます（A を選んでいる場合は今の設定を取り込んでからコピー）。選んでいる側や今の音は変わりません。
- A/B の内容とどちらを選んでいるかは DAW のプロジェクト保存にも残るので、プロジェクトを開き直しても比較を続けられます。

## ライセンス（Licence）

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `SimplePlate-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviVerb 140.vst3`
   - `ReviVerb 140.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviVerb 140.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviVerb 140.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviVerb 140.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviVerb 140.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviVerb 140**（keiso 製）が表示されれば成功です
3. ボーカルやスネアで Decay／Damping の効き、Preset の切り替え、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書
├── Source/
│   ├── DattorroPlate.h         Dattorro型プレート本体（DSP）
│   ├── ParameterSnapshot.h     ユーザープリセット／A/B比較のスナップショット
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー9つ＋Presetボタン＋A/Bボタン＋ON/OFF＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
├── Tools/
│   └── CaptureMain.cpp         UIキャプチャ用ツール（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.1.0（2026-12-14）

- 表示中のプリセットをもう一度選ぶと、編集した値をプリセットの値に戻せるようになりました（プリセット再選択の修正）
- 工場プリセットを5種 → 10種に増やしました（2026-12-04 追加： Short Plate / Bright Air / Warm Vocal / Huge Plate / Lo-Fi Plate。元の5種の並びと値はそのままです）
- 名称を **Simple Plate** から **ReviVerb 140** に変更しました（2026-12-03、ReviVerb シリーズへの改名に合わせたもの。モデルの実機はビンテージなプレートリバーブのままで、製品名には含めません）。プラグインコード（SPlt）やバンドル ID は変えていないので、DAW の認識はこれまで通りです。ユーザープリセットの保存先フォルダも `keiso/ReviVerb 140/User Presets` になりました（v1.1.0 は未リリースで旧フォルダにプリセットは存在しないため、移行は不要です）
- ユーザープリセット（名前を付けて保存／呼び出し／削除、Preset メニュー内に「User: 名前」で表示）と A/B 比較を追加。A/B には A から B へのコピーボタン（>）も追加（ReviVerb 480 と同じ仕様）
- Mix の初期値を 30 % → 100 % に変更（センド使用前提。保存済みプロジェクトの設定は変わりません）
- パラメーターを速く動かしたときの音の揺れ対策（リバーブ共通の修正）：Pre-Delay をデュアルタップ・クロスフェード化（90ms）、他のパラメーターのスムージングを 120ms に延長、プリセット切り替え時にウェット音の短いフェードを追加

### v1.0.0（2026-12-02）初版
