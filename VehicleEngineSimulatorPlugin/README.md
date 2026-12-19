
## 17. Phase 6：専用Vehicle Asset Editor基盤

Phase 6では、`UVehicleDataAsset`をUnreal Editorから直接開く専用Asset Editor基盤を追加しました。`FVehicleAssetTypeActions`をAssetToolsへ登録しているため、Vehicle Data Assetをダブルクリックすると`FVehicleAssetEditorToolkit`が起動します。

Toolkitには、車両プレビュー領域、パーツ一覧、Property EditorによるDetailsパネル、構造確認用のValidationパネルを配置しました。パーツ一覧にはパーツID、カテゴリ、重量を表示し、Detailsパネルでは既存の燃料、Engine Simulator参照、出力曲線、駆動系、サスペンション、タイヤ、ブレーキ、空力、リバリー、サウンドなどの`UPROPERTY`を標準のUnreal編集機能で確認できます。Asset EditorのレイアウトはTabManagerで管理し、標準Toolkitの保存、Undo／Redo基盤を利用します。

現段階のプレビュー領域は、Phase 6のEditor接続境界を示すプレースホルダーです。実際のPreview Scene、Static／Skeletal Meshの表示、パーツ選択と3D表示の双方向同期、インポート操作、詳細な検証ルール、自動保存、コピー・複製操作は後続のPhase 6増分およびPhase 7で実装します。未実装部分をUI上で明示し、未接続の機能を完成済みとして扱わない設計にしています。

静的確認は`tools/phase6_static_validate.py`で実行できます。UE5.9本体とUnrealBuildToolはこの環境にないため、Engineによるコンパイル、Editor起動、実Asset生成は未検証です。
