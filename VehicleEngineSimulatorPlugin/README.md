
## 15. Phase 5：データベース・プリセット・破損・出力・最適化

Phase 5では、制作した車両を再利用・比較・交換できるようにするためのデータ構造を追加しました。`FVehiclePresetReference`はエンジン、変速機、サスペンション、タイヤ、ブレーキ、空力などのプリセット参照を保存するための共通形式です。プリセットはID、表示名、説明、元Asset、タグを持ち、純正仕様・チューニング仕様・競技仕様を分離して管理できます。

`UVehicleDatabaseAsset`は車両ID、表示名、メーカー、年式、Assetパス、タグをまとめるデータベースAssetです。将来の検索、メーカー分類、年式分類、車両比較画面、プリセット一覧へ接続できます。

`FVehicleDamageDefinition`はパーツ単位の破損設定を保存します。耐久値、破損判定閾値、破損時の脱落、破損マテリアルを記録します。現在は設定保存と出力のみで、実際の衝突判定、破損アニメーション、物理脱落、破損シミュレーションは別の物理・ダメージシステムに接続する段階です。

`FVehicleExportService`は車両データを交換用JSONへ出力します。データバージョン、車両名、乾燥重量、Engine Simulator参照、エンジン出力曲線、燃料タンク、チューニングバリアント、破損定義を出力します。JSONはUnreal Assetそのものの代替ではなく、検証、バックアップ、外部ツール連携、再インポートのための交換形式です。Asset参照やテクスチャ本体は別途UnrealのAsset管理と組み合わせます。

`BuildOptimizationReport()`は、パーツ数、マテリアル数、テクスチャ参照数、テレメトリーサンプル数を集計し、LOD、パーツ統合、マテリアルスロット統合、テレメトリー分割・ダウンサンプリングの推奨を返します。自動的に元Assetを破壊する最適化は行わず、推奨事項を提示してユーザーが適用する方式です。

Phase 5で追加したものは、保存・出力・検証・推奨の基盤です。車両データベース検索UI、プリセット適用UI、差分表示、完全なJSON再インポート、Asset依存関係の自動修復、実破損物理、LOD自動生成、実プロジェクトでのパッケージング検証は今後のEditor／Build工程で追加します。

## 17. Phase 6：専用Vehicle Asset Editor基盤

Phase 6では、`UVehicleDataAsset`をUnreal Editorから直接開く専用Asset Editor基盤を追加しました。`FVehicleAssetTypeActions`をAssetToolsへ登録しているため、Vehicle Data Assetをダブルクリックすると`FVehicleAssetEditorToolkit`が起動します。

Toolkitには、車両プレビュー領域、パーツ一覧、Property EditorによるDetailsパネル、構造確認用のValidationパネルを配置しました。パーツ一覧にはパーツID、カテゴリ、重量を表示し、Detailsパネルでは既存の燃料、Engine Simulator参照、出力曲線、駆動系、サスペンション、タイヤ、ブレーキ、空力、リバリー、サウンドなどの`UPROPERTY`を標準のUnreal編集機能で確認できます。Asset EditorのレイアウトはTabManagerで管理し、標準Toolkitの保存、Undo／Redo基盤を利用します。

現段階のプレビュー領域は、Phase 6のEditor接続境界を示すプレースホルダーです。実際のPreview Scene、Static／Skeletal Meshの表示、パーツ選択と3D表示の双方向同期、インポート操作、詳細な検証ルール、自動保存、コピー・複製操作は後続のPhase 6増分およびPhase 7で実装します。未実装部分をUI上で明示し、未接続の機能を完成済みとして扱わない設計にしています。

静的確認は`tools/phase6_static_validate.py`で実行できます。UE5.9本体とUnrealBuildToolはこの環境にないため、Engineによるコンパイル、Editor起動、実Asset生成は未検証です。

## 18. Phase 7：モデルインポートとパーツ制作基盤

Phase 7では、形式ごとに処理が分散しないよう、`FVehicleImportSettings`、`FVehicleImportAnalysis`、`UVehicleImportService`を追加しました。対応形式はKN5、FBX、OBJ、glTF、GLBです。入力ファイルの存在、拡張子、推奨出力先、再利用設定、ノードからのパーツ生成方針、ピボット・左右ミラー設定を共通の設定として保持します。

KN5については既存のC++ `FKn5Reader`をEditor側から呼び出し、ヘッダー認識、メッシュ数、Skinned Mesh数、マテリアル数、警告、エラーを解析結果へ反映します。保護・暗号化されたKN5、認識できないヘッダー、存在しない入力はインポート可能とせず、推測による補完も行いません。FBX、OBJ、glTF、GLBはUnreal Editorの各Import Factoryへ委譲する境界を明示し、解析サービスがジオメトリを勝手に生成しない設計です。

`RecordImport()`は、成功・失敗、入力形式、絶対パス、警告、エラーを`UVehicleDataAsset::ImportHistory`へ追加してAssetをDirtyにします。元ファイルを上書きせず、再インポート時の重複回避や実Asset生成は既存のAsset Generation Serviceおよび後続Editor接続へ渡せるようにしています。

静的確認は`tools/phase7_static_validate.py`で実行できます。UE5.9のImport Factory、Preview Scene、Static／Skeletal Mesh生成を実際に起動する検証は、UE5.9本体を含む環境で行う必要があります。

## 19. Phase 8：物理バックエンドと走行テスト基盤

Phase 8では、`UVehiclePhysicsAdapterComponent`を追加し、同じ`UVehicleDataAsset`を物理バックエンドへ渡すための共通境界を作成しました。`IVehiclePhysicsBackendAdapter`はバックエンド名、利用可能性、状態送信を抽象化し、Chaos Vehiclesなどの実物理実装を後から接続できる契約にしています。現在のRuntime実装は、外部物理エンジンを装って結果を生成せず、明示的に`Estimate`状態として基礎式による推定を行います。

推定ステップでは、Engine Simulatorの出力曲線からRPMごとのトルクを取得し、変速比、ファイナルドライブ、駆動効率、ホイール半径から駆動力を計算します。空気抵抗、転がり抵抗、ブレーキ抵抗を加味し、速度、加速度、RPM、ギア、接地状態を`FVehiclePhysicsState`へ保存します。入力はスロットル、ブレーキ、ステアリング、ギアを持つ`FVehicleControlInput`として共通化しています。

燃料は既存の`UVehicleMassFuelComponent`へ接続します。推定ステップごとにスロットルに応じて燃料を消費し、燃料質量、車両総重量、タンク位置を使って重心を再計算します。その結果、走行中に燃料が減ると総重量と重心が更新され、物理Adapterの状態にも反映されます。Preview、Estimate、Simulation、Recordedを列挙値で区別できるため、推定値を実物理結果として扱わない構造です。

静的確認は`tools/phase8_static_validate.py`で実行できます。UE5.9本体、Chaos Vehicles、実車Actor、入力マッピングがないため、実物理シミュレーション、タイヤ接地、サスペンション作動、Editor走行テストの起動検証は未実施です。これらはAdapter実装を差し替える次工程で接続します。

## 20. Phase 9：テレメトリー、解析、比較、チューニング基盤

Phase 9では、`UVehicleTelemetryService`と`UVehicleTelemetryRecorderComponent`を追加しました。`FTelemetryRecording`の妥当性を検証し、時系列の並び、負の時刻、空記録、Preview／Dummyデータの扱いを明示します。実走行データと簡易・仮データを区別したまま、検証済みの記録だけを`UVehicleDataAsset::TelemetryRecordings`へ保存できます。

記録は`StartRecording()`、`CaptureSample()`、`StopRecording()`で保存でき、`BeginPlayback()`では任意の時刻を線形補間して再生します。速度、RPM、スロットル、ブレーキ、速度ベクトル、車体回転を補間し、ギアは隣接サンプルの近い側を選択します。`CompareRecordings()`は共通時間範囲を一定間隔でサンプリングし、速度、RPM、スロットル、ブレーキの差分を`FTelemetryComparisonPoint`として返します。

`EvaluateTuningVariant()`は、保存済みEngine Simulator出力曲線のピーク出力にエンジン出力倍率を適用し、ベースラインとの差分を評価します。ファイナルドライブ、サスペンション、タイヤの倍率は設定値として保持しますが、実測結果を偽装せず、実物理バックエンドが必要であることを仮定として出力します。これにより、解析画面は推定値・実物理値・記録値を区別して表示できます。

静的確認は`tools/phase9_static_validate.py`で実行できます。グラフ描画、複数記録のEditor重ね合わせ、Chaos実走行データからの自動Capture、実物理によるチューニング効果の測定は、UE5.9 EditorとPhase 8の物理Adapter接続後に追加します。

## 21. Phase 10：マテリアル、リバリー、サウンド、アニメーション基盤

Phase 10では、`UVehiclePresentationService`を追加し、VehicleDataAssetに保存された表示・音響・アニメーション設定をRuntimeで評価できるようにしました。マテリアルスロットのMetallic、Roughnessを0〜1へ正規化し、名前なしスロットや不正な値を警告・エラーとして扱います。編集後はAssetをDirtyにして保存対象へ反映します。

リバリーはレイヤー数、左右ミラー対象数、テクスチャ未設定レイヤーを`FVehicleLiveryPlan`へ集計します。実テクスチャ合成やUVペイントはEditor側の描画工程へ分離し、解析段階でテクスチャを勝手に生成しません。`FAnimationTrackData`はキーフレーム数と時刻順を検証し、`SampleAnimationTrack()`で時刻に応じたTransform補間を行います。キーが不正な場合は利用可能な範囲だけを評価します。

サウンドは`FSoundChannelData`をRPM、スロットル、負荷へ連動させ、実行時の音量・ピッチ・有効ソースを`FVehicleSoundRuntimeValue`へ返します。Engine Simulator音源を指定したチャンネルは、既存Engine Simulatorを参照する設定を優先し、別の生成音源へ置き換えません。Engine Simulatorの利用フラグやスクリプトが未設定の場合は警告対象です。

ダッシュボードはテレメトリーチャンネル値をゲージ、針、テキスト、警告灯などの要素へ結び付け、警告灯は値が0.5を超えたときに警告状態として返します。実マテリアル生成、3Dビューポートへのリバリー適用、タイムラインUI、音声Assetの実再生、UMG／Slateダッシュボード表示は、UE5.9 Editor接続工程で追加します。

静的確認は`tools/phase10_static_validate.py`で実行できます。

## 22. Phase 11：データベース、プリセット、依存関係、破損基盤

Phase 11では、`UVehicleManagementService`を追加し、既存の`UVehicleDatabaseAsset`、`FVehiclePresetReference`、`FVehicleTuningVariant`、`FVehicleDamageDefinition`を一貫した管理APIへ接続しました。データベース検索は車両ID、表示名、メーカー、年式、タグを条件にでき、条件未指定時の挙動も明示しています。

車両Assetの複製は`DuplicateVehicleAsset()`でUnrealのObject複製機構を使い、元Assetを変更せず派生Assetを作成します。依存関係検証では、パーツIDの重複、存在しない親パーツ、未設定Asset参照、破損定義からの欠損パーツ参照、プリセットIDの重複や参照切れを検出します。自動修復や推測による参照差し替えは行わず、エラーと警告を`FVehicleDependencyIssue`として返します。

プリセットは参照先が存在するかを`FVehiclePresetApplicationPlan`として確認し、参照パスが空の場合は適用可能と扱いません。チューニングバリアントは標準値1.0との変更差分を`FVehicleTuningDiffEntry`へ変換し、適用前後を確認できるようにします。実際のプリセットAssetロードと各カテゴリへの反映はEditor／Asset管理工程へ分離しています。

破損は`EvaluateDamage()`で耐久値、破損判定閾値、破損時マテリアル、脱落フラグを評価します。物理的な衝突判定、実際のマテリアル切替、パーツ脱落は行わず、`FVehicleDamageRuntimeState`に結果を返します。これにより、破損設定を将来の物理Adapterから独立して保存できます。

静的確認は`tools/phase11_static_validate.py`で実行できます。UE5.9 Editor上のAsset検索UI、実プリセットAssetロード、参照修復ウィザード、衝突物理、実マテリアル切替は未接続です。

## 23. Phase 12：出力、互換性、最適化、品質保証基盤

Phase 12では、`UVehicleQualityService`を追加し、既存JSON出力を品質検証とパッケージ計画へ接続しました。`FVehicleQualitySettings`でパーツ数、マテリアルスロット数、テレメトリーサンプル数の上限、Asset参照必須、Engine Simulator参照必須を設定できます。`ValidateForExport()`は依存関係、表示名、データバージョン、リバリー参照を確認し、Info／Warning／Errorを分けた`FVehicleQualityIssue`として返します。

LODとコリジョンは、現在のVehicleDataAssetだけではUnreal Meshの実データを検証できないため、自動合格にせず`LOD_UNVERIFIED`、`COLLISION_UNVERIFIED`として警告します。これにより、未検証項目を品質保証済みと誤認しません。`ValidateBatch()`では複数車両を同じ規則で一括検証できます。

`BuildDeterministicFingerprint()`は、同じVehicleDataAssetから同じJSONが生成されることを確認するため、出力JSONのCRCベース指紋を生成します。`BuildPackagePlan()`はJSON、マニフェスト、依存Assetパス、検証結果をまとめ、`ExportJsonAndManifest()`はJSON交換ファイルと`VehiclePackageManifest-1`マニフェストを別出力先へ保存します。元Assetは上書きせず、依存関係と指紋をマニフェストへ記録します。

静的確認は`tools/phase12_static_validate.py`で実行できます。Unreal標準Asset移行、実参照収集、LOD／コリジョンのMesh検査、Cook前検証、Packaging、UE5.9 Editor起動、変換器を含む完全な回帰テストは、UE5.9本体を含む環境で追加検証する必要があります。

## 24. 既存実処理の修正版・今回の修正範囲

添付の修正指示書に基づき、KN5 Readerはメッシュの頂点座標、法線、UV、タンジェント、インデックス、ノードTransform、Skinned Meshのウェイト・ボーンインデックス・逆バインド行列を中間データへ保持するよう修正しました。変換器の標準KN5レイアウトに従い、未対応形式を推測せず、ファイル境界・文字列長・要素数・巨大テクスチャを拒否します。

外部KN5変換完了とUnreal Asset生成完了を混同しないよう、Asset生成結果に`bExternalConversionCompleted`、`bUnrealAssetsGenerated`、`bRequiresUnrealEditorImport`を追加しました。UE5.9 Editorを介した実Asset生成が完了していない場合、成功扱いにせず明示的な警告を返します。

UE5.9本体がないため、C++コンパイル、UHT、実3Dビューポート、Editor Import Factory、Static／Skeletal Mesh Asset生成、Material／Texture保存、Chaos走行、Cook、Packagingは今回も未検証です。静的検証の合格をUE5.9動作確認済みとは扱いません。

## 25. 添付指示書対応：パーツ編集実処理

`FVehiclePartData`へ`LocalTransform`と`bVisible`を追加し、`UVehiclePartEditingService`でパーツの追加、削除、複製、名前変更、親子変更、表示・非表示変更を実行できるようにしました。各操作は`Modify()`と`MarkPackageDirty()`を呼び出してVehicleDataAssetへ保存対象として反映します。

親子変更と親パーツ削除では、変更前のワールドTransformを計算し、新しい親に対する相対Transformを再計算するため、位置・回転・スケールが不正に飛ばないようにしています。循環参照、欠損親、重複PartId、無効な名前はエラーとして拒否します。パーツ名変更時は子パーツの親参照と破損定義のPartIdも更新します。

このサービスはデータ編集処理を実装したものであり、UE5.9の3Dビューポート上のマウス操作、実Mesh表示、Transform Gizmoとの接続は別途UE5.9 Editor実装が必要です。

## 26. 添付Engine Simulatorとの直接連携

添付された`engine-sim-master`の実装を調査した結果、このEngine Simulatorは起動時に実行ファイルから見た`../assets/main.mr`を読み込み、`main.mr`からエンジン定義をimportして実行します。Machine Make Toolではこの仕様に合わせ、`UEngineSimulatorIntegrationService`をEditorモジュールへ追加しました。

添付された`engine-sim-build_0_1_11a.zip`のビルド版Runtimeを`ThirdParty/EngineSimulatorRuntime`としてプラグインへ同梱しました。`EngineSimulatorRuntimeRoot`を空欄にした場合は、この同梱Runtimeを自動検出します。外部Runtimeを使う場合だけ`EngineSimulatorRuntimeRoot`へ別のRuntimeフォルダを指定します。`EngineSimulatorScriptFile`にはRuntimeの`assets`以下にある既存の`.mr`ファイル、または絶対パスを指定し、`EngineSimulatorEngineNode`には既存スクリプトの公開Engine node名を指定できます。Asset Editorのメイン画面には「Engine Simulatorで開く」「現在の設定を書き出す」「最新設定で再読み込み」「確認用ファイルを保存」「Engine Simulatorの終了」を追加しました。

出力時は正式なVehicleDataAssetを直接書き換えず、`Saved/EngineSimulatorReview/<車両名>/Runtime`へEngine Simulator Runtimeをコピーします。その上で`assets/main.mr`と`assets/engines/machine_make_tool/<車両名>.mr`を生成し、確認用コピーだけを起動します。起動中のプロセス、読み込み中のmain／engine script、同期状態、最終出力時刻はAssetとEditor UIへ表示します。確認用ファイル側を変更しても正式Assetを自動上書きする読み戻し処理は実装していません。

添付本体のスクリプト構造が明示的に持つ置換可能な`bore`、`stroke`、`redline`ラベルだけを検証付きで置換します。圧縮比、シリンダー数、クランク、コンロッド、ピストン、カム、バルブ、吸排気、点火、過給機は、元スクリプトの構造を推測して値を捏造しないため、未対応または警告として返します。特に圧縮比はEngine Simulatorの既存ソース例では`compression_height`等の構造依存値であり、単純な`compression_ratio`置換は行いません。

`tools/engine_sim_integration_static_validate.py`は、同梱Engine Simulatorの`main.mr`起動契約、Runtime自動検出、確認用Runtime分離、非対応項目の明示、プロセス起動・終了API、UIボタン接続を検証します。ただし、このSandboxはLinuxであり、同梱実行ファイルはWindows向け`bin/engine-sim-app.exe`です。そのため、UE5.9 Windows Editor上での実プロセス起動、生成`.mr`の本体コンパイル、音声・計算結果の実機確認は未検証です。

書き出し時に確定したレビュー保存先とRuntimeルートはEditorサービスが保持し、`ReloadLatestReview()`で文字列から階層を再構築しません。これにより`Runtime/Runtime`等の二重追加を防ぎます。「現在の設定を書き出す」と「確認用ファイルを保存」は別API（`ExportForReview()`／`SaveReviewCopy()`）に分離し、後者は指定された保存先へ正式Assetを変更せずにコピーします。現在のUIの保存先は安全な既定値であるProject Saved directoryへ接続しており、任意のOSフォルダ選択ダイアログは未実装です。

Engine Simulatorのプロセス起動だけではスクリプト読み込み・エンジンモデル生成・計算成功とは判定しません。提供されたWindows RuntimeにはMachine Make ToolへDyno結果や生成音声を返す標準IPC／エクスポート契約が確認できないため、ステータスには「Process running; script load/calculation not externally confirmed」と表示します。RPM・Torque・Powerの実計算結果取得、WAV等の音声取り込み、KsRacing独自音響Runtimeへの変換は未実装であり、既存の保存済み出力曲線やEngine Simulator参照を実測結果として扱いません。

上流Engine Simulatorの正式MITライセンス全文は`ThirdParty/EngineSimulatorRuntime/LICENSE`へ収録し、配布時の通知をリポジトリ直下の`ThirdPartyNotices.md`へ記載しました。Runtime内のJosefin Sans（SIL OFL）とRoboto（Apache）の既存ライセンス文書は保持しています。一方、提供ビルドに含まれるSDL2、FFmpeg、codec、画像・暗号DLL等の正確なバージョンとライセンス本文はZIPだけでは確定できないため、`ThirdPartyNotices.md`で要確認として明示しています。依存ライセンスを推測して配布完了とは扱っていません。

追加修正として、`UEngineSimulatorScriptAnalyzer`をRuntimeへ追加しました。`.mr`本文を元のまま保持し、node宣言、node内のparameter、値の生文字列、単位名、行番号、ソースCRCを抽出します。文字列を考慮したコメント除去、波括弧・丸括弧・角括弧の対応、未終了文字列、node不在を検証し、構文エラーがある場合はEngine Simulator用書き出しを拒否します。解析結果と元スクリプトは`UVehicleDataAsset`へ保存され、JSON出力にも解析ハッシュ、構文検証結果、未対応パラメータ一覧を含めます。

この解析器はEngine Simulatorのコンパイラそのものではなく、提供Runtimeの完全な文法・型検証を代替しません。したがって、解析成功はEngine Simulator本体でのコンパイル成功や計算成功を意味しません。また、解析結果から存在しないnodeやparameterを生成する変換は行っていません。

エンジン出力曲線には`EngineSimulatorCalculated`、`MachineMakeEstimated`、`UserEdited`、`Unknown`の出所を保持できるようにしました。各点のPowerはトルクとRPMから再計算し、最大トルク・最大出力・発生RPM・アイドルRPM・最高RPMを`FEngineOutputSummary`へ集計します。ユーザー編集済みの点は再計算時にトルク値を上書きせず、出力JSONにも出所と編集状態を保存します。実際のEngine Simulator計算結果を取得できていない場合に、推定値を計算値へ格上げする処理はありません。

Engine Simulator本体から標準IPCで結果を取得できない制約に対して、`FEngineSimulatorResultImporter`へ検証付きCSV取り込みを追加しました。`rpm`と`torque_nm`列を必須とし、任意の`power_kw`列は信頼せず、RPMとトルクから再計算します。負値、非数値、重複RPM、空データは拒否し、成功した結果だけを`EngineSimulatorCalculated`としてAssetへ適用できます。これは外部へ実際に出力されたCSVを取り込む入口であり、Engine Simulatorプロセスの起動や計算成功を偽装するものではありません。

Asset EditorのEngine Simulatorパネルへ「Engine Simulator計算CSVを取り込む」ボタンを追加しました。OSのファイル選択ダイアログからCSVを選択し、検証に成功した場合だけ出力曲線へ適用します。適用元CSVのパスと時刻はVehicleDataAssetおよびJSONへ保存されます。CSV検証失敗時は正式Assetを変更しません。


## 追加実装（2026-12-19）

### KsRacing Engine Audio Runtimeデータ

`KsRacingEngineAudioRuntime`を追加し、Engine Simulator解析結果から独自音響Runtimeへ渡すための保存形式を用意しました。VehicleDataAssetには、気筒数、点火順序、吸排気寸法、ターボ慣性、最大過給圧、元スクリプト、データ出所、警告を保存できます。JSON出力にも同じ情報を含めます。

Runtime評価APIは、RPM・スロットル・負荷・ターボ回転数・過給圧・スロットル閉鎖状態から、4ストロークの燃焼パルスレート、排気脈動振幅、吸気振幅、ターボ音振幅、ブローオフ振幅を算出します。これはUE5の実サンプル波形やAudio Render Graphを生成するものではなく、音響生成へ渡す状態評価層です。点火順序に基づく音色差、実際の音声出力、SoundWave生成、オーディオスレッド上の再生はUE5.9実機で未検証・未実装です。

### 燃料消費の推定区分

推定物理バックエンドの燃料消費を、スロットルだけの比例計算から、トルク・出力負荷・RPM・スロットルを組み合わせた推定へ変更しました。`FVehiclePhysicsState::FuelConsumptionSource`には`MachineMakeEstimated`を設定し、Engine Simulator実測値と混同しないようにしています。Engine Simulatorから燃料消費量を取得するIPCまたは結果形式は、同梱Runtimeから確認できていないため、実測値としての適用は未実装です。
