
## 18. Phase 7：モデルインポートとパーツ制作基盤

Phase 7では、形式ごとに処理が分散しないよう、`FVehicleImportSettings`、`FVehicleImportAnalysis`、`UVehicleImportService`を追加しました。対応形式はKN5、FBX、OBJ、glTF、GLBです。入力ファイルの存在、拡張子、推奨出力先、再利用設定、ノードからのパーツ生成方針、ピボット・左右ミラー設定を共通の設定として保持します。

KN5については既存のC++ `FKn5Reader`をEditor側から呼び出し、ヘッダー認識、メッシュ数、Skinned Mesh数、マテリアル数、警告、エラーを解析結果へ反映します。保護・暗号化されたKN5、認識できないヘッダー、存在しない入力はインポート可能とせず、推測による補完も行いません。FBX、OBJ、glTF、GLBはUnreal Editorの各Import Factoryへ委譲する境界を明示し、解析サービスがジオメトリを勝手に生成しない設計です。

`RecordImport()`は、成功・失敗、入力形式、絶対パス、警告、エラーを`UVehicleDataAsset::ImportHistory`へ追加してAssetをDirtyにします。元ファイルを上書きせず、再インポート時の重複回避や実Asset生成は既存のAsset Generation Serviceおよび後続Editor接続へ渡せるようにしています。

静的確認は`tools/phase7_static_validate.py`で実行できます。UE5.9のImport Factory、Preview Scene、Static／Skeletal Mesh生成を実際に起動する検証は、UE5.9本体を含む環境で行う必要があります。
