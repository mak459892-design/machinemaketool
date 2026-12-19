
## 22. Phase 11：データベース、プリセット、依存関係、破損基盤

Phase 11では、`UVehicleManagementService`を追加し、既存の`UVehicleDatabaseAsset`、`FVehiclePresetReference`、`FVehicleTuningVariant`、`FVehicleDamageDefinition`を一貫した管理APIへ接続しました。データベース検索は車両ID、表示名、メーカー、年式、タグを条件にでき、条件未指定時の挙動も明示しています。

車両Assetの複製は`DuplicateVehicleAsset()`でUnrealのObject複製機構を使い、元Assetを変更せず派生Assetを作成します。依存関係検証では、パーツIDの重複、存在しない親パーツ、未設定Asset参照、破損定義からの欠損パーツ参照、プリセットIDの重複や参照切れを検出します。自動修復や推測による参照差し替えは行わず、エラーと警告を`FVehicleDependencyIssue`として返します。

プリセットは参照先が存在するかを`FVehiclePresetApplicationPlan`として確認し、参照パスが空の場合は適用可能と扱いません。チューニングバリアントは標準値1.0との変更差分を`FVehicleTuningDiffEntry`へ変換し、適用前後を確認できるようにします。実際のプリセットAssetロードと各カテゴリへの反映はEditor／Asset管理工程へ分離しています。

破損は`EvaluateDamage()`で耐久値、破損判定閾値、破損時マテリアル、脱落フラグを評価します。物理的な衝突判定、実際のマテリアル切替、パーツ脱落は行わず、`FVehicleDamageRuntimeState`に結果を返します。これにより、破損設定を将来の物理Adapterから独立して保存できます。

静的確認は`tools/phase11_static_validate.py`で実行できます。UE5.9 Editor上のAsset検索UI、実プリセットAssetロード、参照修復ウィザード、衝突物理、実マテリアル切替は未接続です。
