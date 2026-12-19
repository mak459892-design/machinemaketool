
## 23. Phase 12：出力、互換性、最適化、品質保証基盤

Phase 12では、`UVehicleQualityService`を追加し、既存JSON出力を品質検証とパッケージ計画へ接続しました。`FVehicleQualitySettings`でパーツ数、マテリアルスロット数、テレメトリーサンプル数の上限、Asset参照必須、Engine Simulator参照必須を設定できます。`ValidateForExport()`は依存関係、表示名、データバージョン、リバリー参照を確認し、Info／Warning／Errorを分けた`FVehicleQualityIssue`として返します。

LODとコリジョンは、現在のVehicleDataAssetだけではUnreal Meshの実データを検証できないため、自動合格にせず`LOD_UNVERIFIED`、`COLLISION_UNVERIFIED`として警告します。これにより、未検証項目を品質保証済みと誤認しません。`ValidateBatch()`では複数車両を同じ規則で一括検証できます。

`BuildDeterministicFingerprint()`は、同じVehicleDataAssetから同じJSONが生成されることを確認するため、出力JSONのCRCベース指紋を生成します。`BuildPackagePlan()`はJSON、マニフェスト、依存Assetパス、検証結果をまとめ、`ExportJsonAndManifest()`はJSON交換ファイルと`VehiclePackageManifest-1`マニフェストを別出力先へ保存します。元Assetは上書きせず、依存関係と指紋をマニフェストへ記録します。

静的確認は`tools/phase12_static_validate.py`で実行できます。Unreal標準Asset移行、実参照収集、LOD／コリジョンのMesh検査、Cook前検証、Packaging、UE5.9 Editor起動、変換器を含む完全な回帰テストは、UE5.9本体を含む環境で追加検証する必要があります。
