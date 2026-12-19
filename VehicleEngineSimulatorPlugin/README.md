
## 19. Phase 8：物理バックエンドと走行テスト基盤

Phase 8では、`UVehiclePhysicsAdapterComponent`を追加し、同じ`UVehicleDataAsset`を物理バックエンドへ渡すための共通境界を作成しました。`IVehiclePhysicsBackendAdapter`はバックエンド名、利用可能性、状態送信を抽象化し、Chaos Vehiclesなどの実物理実装を後から接続できる契約にしています。現在のRuntime実装は、外部物理エンジンを装って結果を生成せず、明示的に`Estimate`状態として基礎式による推定を行います。

推定ステップでは、Engine Simulatorの出力曲線からRPMごとのトルクを取得し、変速比、ファイナルドライブ、駆動効率、ホイール半径から駆動力を計算します。空気抵抗、転がり抵抗、ブレーキ抵抗を加味し、速度、加速度、RPM、ギア、接地状態を`FVehiclePhysicsState`へ保存します。入力はスロットル、ブレーキ、ステアリング、ギアを持つ`FVehicleControlInput`として共通化しています。

燃料は既存の`UVehicleMassFuelComponent`へ接続します。推定ステップごとにスロットルに応じて燃料を消費し、燃料質量、車両総重量、タンク位置を使って重心を再計算します。その結果、走行中に燃料が減ると総重量と重心が更新され、物理Adapterの状態にも反映されます。Preview、Estimate、Simulation、Recordedを列挙値で区別できるため、推定値を実物理結果として扱わない構造です。

静的確認は`tools/phase8_static_validate.py`で実行できます。UE5.9本体、Chaos Vehicles、実車Actor、入力マッピングがないため、実物理シミュレーション、タイヤ接地、サスペンション作動、Editor走行テストの起動検証は未実施です。これらはAdapter実装を差し替える次工程で接続します。
