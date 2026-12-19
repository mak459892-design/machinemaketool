# Vehicle Engine Simulator Integration / Vehicle Authoring Plugin

Unreal Engine 5.9を対象とした汎用車両制作・編集ツールの基礎プラグインです。Assetto Corsa専用ツールではなく、車両データを特定の物理エンジンや音声実装から分離し、将来の物理バックエンド・レンダリング・サウンドシステムへ接続できることを目的としています。

このリポジトリに含まれるものは、車両制作ツール全体のRuntimeデータ基盤と静的検証可能な計算・インポート境界です。UE5.9のEditor実行環境がない状態で、未実装のUIや実際のインポーターを実装済みとして扱わないようにしています。

## 1. 現在の実装範囲

### Runtime / Editorモジュール

`VehicleEngineSimulatorRuntime`はゲーム実行時にも利用できるデータ構造・車両状態・計算を担当します。ここにはエディター専用のSlate UIやアセット編集処理を入れません。

`VehicleEngineSimulatorEditor`はエディター側の拡張点です。現在はモジュールの最小エントリポイントのみを持ち、今後、専用Asset Editor、Detailsパネル、3Dビューポート、インポートウィザード、グラフエディターを追加するための分離境界になっています。

### 車両データAsset

`UVehicleDataAsset`は車両一台分の編集データを保存するデータAssetです。物理エンジンのActorや音声コンポーネントそのものを直接保存するのではなく、入力値・構造・参照・検証結果の元となるデータを保存します。

主な内容は次の通りです。

- データバージョン、車両名
- 車両乾燥重量、基本重心、パーツ質量
- 燃料タンク容量、燃料密度、タンク位置、タンク乾燥重量
- Engine Simulatorの`.mr`スクリプトとエンジンノード
- RPMごとのトルク・出力曲線
- 駆動方式、トランスミッション、デファレンシャル
- 四輪独立のサスペンション基本値
- タイヤ、ブレーキ、空力
- 車両パーツ階層
- インポート履歴
- テレメトリーチャンネル
- 三面図参照画像
- サスペンションジオメトリ定義
- マテリアルスロット、リバリー レイヤー
- パーツアニメーション
- サウンドチャンネル
- ダッシュボード要素

## 2. 燃料・重量・重心の計算

`UVehicleMassFuelComponent`は車両の質量状態をRuntimeで計算します。

燃料重量は次の式です。

```text
fuel_mass = current_fuel_liters * fuel_density_kg_per_liter
```

タンク乾燥重量は車両乾燥重量に含まれ、燃料消費では減少しません。タンク内燃料だけが減少します。

```text
dry_mass = base_vehicle_mass
          + part_mass_sum
          + tank_dry_mass_sum

total_mass = dry_mass + fuel_mass
```

車両重心は質量モーメントから再計算します。

```text
center_of_mass = (dry_mass_moment + fuel_mass_moment) / total_mass
```

各タンクの燃料モーメントは、タンク位置とその時点の燃料重量から求めます。そのため、前方・後方・左右など異なる位置に複数タンクを置いた場合でも、燃料消費に伴う総重量と重心移動を表現できます。

`ConsumeFuel()`、`SetFuelLiters()`、`RecalculateMassState()`を通じて状態を更新し、変更時には`OnMassStateChanged`を通知します。

## 3. Engine Simulator連携

提供されたEngine Simulator Community Editionは、`.mr`スクリプトをスタンドアロンアプリケーションで実行する構成でした。Unrealへ直接リンクできるC++ SDK、組み込み用音声API、公開された音声ストリームインターフェースは提供物に含まれていません。

そのため、このプラグインはEngine Simulatorの音を再実装しません。次の情報だけを車両データとして保持します。

- 既存Engine Simulatorの`.mr`スクリプトパス
- 使用するエンジンノード名
- Engine Simulatorを音源とするかどうか
- 車両性能に反映するトルク／出力カーブ

`UEngineSimulatorBridge`は音声生成器ではなく、Engine Simulatorを既存音源として指定し、保存されたエンジン出力曲線からRPMごとのトルクと出力を参照するデータブリッジです。将来、Engine Simulator側または別の音声連携方法が確立した場合も、車両データAssetの構造を変更せずにアダプターを追加できます。

## 4. Phase 2の性能データと計算

`VehicleAuthoringData.h`に次の性能データを定義しています。

- `FTransmissionData`
  - MT、AT、DCT、CVT
  - 前進段数、各ギア比、ファイナル比、リバース比、シフト時間
- `FDifferentialData`
  - LSD有無、加速／減速ロック率、プリロード
- `FSuspensionCornerData`
  - 四輪ごとのスプリング、減衰、キャンバー、トー、ストローク
- `FTireData`
  - 幅、扁平率、リム径、重量、縦／横グリップ
- `FBrakeData`
  - ディスク径、摩擦係数、最大トルク、前後配分、ABS
- `FAerodynamicsData`
  - リフト係数、ドラッグ係数、前面投影面積、圧力中心

`FVehiclePerformanceCalculator`には、物理バックエンドから独立した基礎式を用意しています。

- エンジントルクからホイールトルクへの換算
- エンジンRPM、ギア比、タイヤ半径から車速への換算
- 動圧からダウンフォースとドラッグを算出
- 摩擦係数と速度による簡易制動距離の推定

これらは簡易計算であり、タイヤの温度・荷重感度・空力の車高依存・ABS制御・サスペンション運動学を含む完全な車両物理ではありません。将来の物理実装とは明確に分離します。

## 5. Phase 3の制作データ

### 三面図トレース

`FOrthographicReference`は前面・側面・上面画像を保持します。

- 画像参照
- 透明度
- 基準寸法
- 2Dオフセット
- 回転

Editor側ではこのデータを3Dビューポート上の参照面へ接続し、モデルと実車画像を重ねて確認する予定です。現在は保存データ層のみで、画像を表示するSlate／Viewport実装は未完了です。

### サスペンションジオメトリ

`FSuspensionGeometryDefinition`は四輪ごとのサスペンション構造を定義します。

- アッパーマウント
- ロアマウント
- ホイールキャリア
- タイロッド内側／外側
- 最小／最大ストローク

これを基に、今後次の解析を追加できます。

- ストロークとキャンバーの関係
- ストロークとトーの関係
- バンプステア
- ロールセンター
- キングピン軸
- 可動範囲と干渉

現時点では、実際の運動学ソルバーや3D可視化は未実装です。

### マテリアルとリバリー

`FMaterialSlotData`は車両メッシュのマテリアルスロットを記録し、`FLiveryLayerData`はリバリーのレイヤー構造を記録します。

保存対象には以下を含めています。

- スロット名
- マテリアル参照
- Base Color
- Metallic
- Roughness
- リバリーテクスチャ
- 色、透明度、左右ミラー設定

ブラシ描画、デカール投影、Undo／Redo、UVペイントなどはEditorモジュール側で追加する機能です。

### アニメーション

`FAnimationTrackData`は可動パーツのアニメーション定義です。

- トラック名
- 対象パーツID
- 回転・移動の基準ピボット
- 回転軸
- キー時刻
- キートランスフォーム

ドア、ボンネット、トランク、ワイパー、ステアリング、可変ウイングなどを同一形式で扱えるようにしています。タイムラインUIや入力連動はまだEditor側の実装対象です。

### サウンド設定とダッシュボード

`FSoundChannelData`はエンジン音、吸気、排気、ターボ、トランスミッション、タイヤ、ブレーキなどのサウンドチャンネルを表します。Engine Simulator由来のチャンネルは`bEngineSimulatorSource`で区別します。

`FDashboardElementData`は速度、RPM、燃料、ギア、警告灯などのテレメトリーに接続するダッシュボード要素です。テキスト、ゲージ、針、警告灯、画像を共通データとして保存します。

## 6. インポート設計とKN5の扱い

インポート処理は「形式の識別」「技術検証」「変換」「Asset保存」を分離します。

`FVehicleImportInspector`はファイル拡張子と最小限のヘッダーを確認し、`FVehicleImportReport`を返します。

- FBX
- OBJ
- glTF
- GLB
- KN5
- 不明形式

GLBについては`glTF`マジックを確認します。その他の一般形式は、形式識別とUE標準インポーターへ委譲する境界だけを記録します。

KN5については、現時点で配布されたEngine SimulatorアーカイブにはKN5仕様や既存パーサーが含まれていません。したがって、未確認のマジック値や構造を推測してメッシュを生成しません。

`InspectKn5()`は現在、次の技術検証結果を返します。

- ヘッダー認識可否
- バージョン
- メッシュ変換対応可否
- マテリアル変換対応可否
- 未対応セクション
- 警告

正式なKN5仕様・対応バージョン・ライセンス上利用可能な資料を確認した後に、ヘッダー、ノード、頂点、インデックス、UV、法線、マテリアル、テクスチャ、階層を段階的に追加します。取得できない情報を推測で埋めることはしません。

## 7. データフロー

```text
VehicleDataAsset
    |
    +-- VehicleMassFuelComponent ----> mass / fuel / center of mass state
    |
    +-- EngineSimulatorBridge -------> existing .mr source + output curve
    |
    +-- PerformanceCalculator -------> wheel torque / speed / aero / braking estimate
    |
    +-- ImportInspector --------------> format capability report
    |
    +-- Editor modules ---------------> details / viewport / graphs / import UI
    |
    +-- Physics adapter --------------> future selected vehicle physics backend
```

車両データAssetは物理エンジンに直接依存しません。物理バックエンドを変更しても、車両の諸元・パーツ・燃料・出力曲線・サスペンション設定を維持できることを狙っています。

## 8. データ検証

`FVehicleDataValidator`は、Asset保存前・インポート後・Editorの検証パネルから呼び出せる想定の検証クラスです。

現在確認する項目は以下です。

- データバージョン
- 車両乾燥重量
- Engine Simulatorの`.mr`指定
- エンジン出力曲線の有無
- 燃料容量、密度、初期燃料量
- ギア数とギア比数
- タイヤ幅
- 空力前面積
- パーツID

未実装機能をエラーなしで通すのではなく、必須設定の欠落はエラー、任意機能の未設定は警告として扱う方針です。

## 9. 静的検証

`tools/static_validate.py`は次を検証します。

- `.uplugin`のJSONとモジュール構成
- 必須Runtime／Editorファイル
- Engine Simulatorのソース契約
- 燃料重量・重心計算の実装要素
- Phase 2性能データ
- 性能計算関数
- Phase 3データ構造
- KN5技術検証境界

`tools/phase3_static_validate.py`はPhase 3のデータ構造とKN5検証境界を個別に確認します。

UE5.9のヘッダー、UnrealBuildTool、対象`.uproject`がないため、この環境では実コンパイル、UHT、Editor起動、Slate表示、実インポート、音声再生を検証できません。従って、静的検証の成功はUE5.9でのビルド成功を意味しません。

## 10. 今後の実装順序

1. UE5.9プロジェクトへプラグインを接続し、UHT／UBTでRuntimeをコンパイルする。
2. `UVehicleDataAsset`用の専用Asset Editorを実装する。
3. Detailsパネル、Undo／Redo、自動保存、検証一覧を追加する。
4. 3Dビューポートとパーツ階層を追加する。
5. FBX／OBJ／glTF／GLBをUE標準機能へ接続する。
6. KN5仕様の技術検証結果を確定し、対応範囲を決める。
7. 三面図とサスペンションジオメトリの可視化・解析を追加する。
8. エンジン、変速機、タイヤ、ブレーキ、空力グラフを編集可能にする。
9. マテリアル、リバリー、アニメーション、サウンド、ダッシュボードUIを追加する。
10. 物理バックエンド、走行テスト、テレメトリー、比較、プリセット、出力を追加する。

未実装の機能は、UI上でも「未実装」「簡易計算」「実際の物理計算」を区別して表示する設計にします。

## 11. 提供されたKN5-to-Unreal-converterの利用

添付された`KN5-to-Unreal-converter-main`は、KN5を直接UnrealのC++ Assetへ変換するライブラリではなく、Pythonによる二段階の変換バックエンドです。第一段階でKN5を読み込み、glTF、PNG、`manifest.json`を生成します。第二段階でUnreal Editor PythonからglTFとテクスチャを取り込み、マテリアル、物理マテリアル、レベル、車両関連Assetを生成します。

付属の`tests/test_end_to_end.py`は実行済みで、合成KN5の読み込み、glTF出力、テクスチャ・マテリアル変換、物理サーフェス、配置、再実行時の冪等性まで成功しています。したがって、このツールは本プラグインのKN5変換バックエンドとして利用可能です。

プラグインには`UKn5ConverterBridge`を追加しました。このクラスは、Python実行ファイル、変換ツールのルート、Unreal Editor用インポートスクリプト、出力ディレクトリを設定し、パスの存在確認と実行コマンドの生成を行います。Runtimeから任意の外部プロセスを勝手に実行するのではなく、実際の実行はEditor側でユーザー操作に応じて行う設計です。これにより、ログ表示、キャンセル、エラー処理、権限確認をEditor UIに集約できます。

利用手順は、まず添付アーカイブを展開し、`ConverterRoot`に`kn5conv.py`があるディレクトリを指定します。次に`UnrealImportScript`へ同梱の`unreal/ue_import_track.py`を指定し、`OutputDirectory`を変換結果の保存先にします。変換コマンドで`manifest.json`を生成した後、Unreal EditorのOutput Logからインポートコマンドを実行する流れです。対象プロジェクトではPython Editor Script PluginとglTF／Interchange関連機能を有効にする必要があります。

このアーカイブには明示的なLICENSEファイルが含まれていなかったため、変換器本体をこの公開プラグインへ無断でコピーしていません。現在は外部バックエンドとして接続する方式です。再配布ライセンスが確認できた場合は、サブディレクトリまたはGit submoduleとして固定バージョンを管理できます。保護・暗号化されたKN5の復号は行わず、変換器の仕様どおり拒否します。
