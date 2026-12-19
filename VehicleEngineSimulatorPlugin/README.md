
## 20. Phase 9：テレメトリー、解析、比較、チューニング基盤

Phase 9では、`UVehicleTelemetryService`と`UVehicleTelemetryRecorderComponent`を追加しました。`FTelemetryRecording`の妥当性を検証し、時系列の並び、負の時刻、空記録、Preview／Dummyデータの扱いを明示します。実走行データと簡易・仮データを区別したまま、検証済みの記録だけを`UVehicleDataAsset::TelemetryRecordings`へ保存できます。

記録は`StartRecording()`、`CaptureSample()`、`StopRecording()`で保存でき、`BeginPlayback()`では任意の時刻を線形補間して再生します。速度、RPM、スロットル、ブレーキ、速度ベクトル、車体回転を補間し、ギアは隣接サンプルの近い側を選択します。`CompareRecordings()`は共通時間範囲を一定間隔でサンプリングし、速度、RPM、スロットル、ブレーキの差分を`FTelemetryComparisonPoint`として返します。

`EvaluateTuningVariant()`は、保存済みEngine Simulator出力曲線のピーク出力にエンジン出力倍率を適用し、ベースラインとの差分を評価します。ファイナルドライブ、サスペンション、タイヤの倍率は設定値として保持しますが、実測結果を偽装せず、実物理バックエンドが必要であることを仮定として出力します。これにより、解析画面は推定値・実物理値・記録値を区別して表示できます。

静的確認は`tools/phase9_static_validate.py`で実行できます。グラフ描画、複数記録のEditor重ね合わせ、Chaos実走行データからの自動Capture、実物理によるチューニング効果の測定は、UE5.9 EditorとPhase 8の物理Adapter接続後に追加します。
