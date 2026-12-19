# Third-party notices

## Engine Simulator

- **名称:** Engine Simulator
- **上流プロジェクト:** https://github.com/ange-yaghi/engine-sim
- **著作権表示:** Copyright 2022 AngeTheGreat (Ange Yaghi)
- **ライセンス:** MIT License
- **同梱範囲:** `VehicleEngineSimulatorPlugin/ThirdParty/EngineSimulatorRuntime/` 以下の Engine Simulator 実行ファイル、DLL、`.mr` スクリプト、音声・画像・フォント・シェーダー等のRuntimeデータ
- **ライセンス全文:** `VehicleEngineSimulatorPlugin/ThirdParty/EngineSimulatorRuntime/LICENSE`

Engine SimulatorのMIT License本文は上流リポジトリの正式なLICENSEから変更せず収録しています。バイナリ配布時にも、実行ファイルと同じ配布物へこのファイルおよび上記LICENSEを含めてください。

## Runtime依存ライブラリの調査状況

提供された`engine-sim-build_0_1_11a.zip`には、次の依存バイナリが含まれています。提供ZIP内に各依存ライブラリの完全なLICENSE/NOTICE本文またはバージョン固定情報が同梱されていないものについて、著作権者名・バージョン・適用条件を推測していません。したがって、下表の「要確認」は、配布前に依存元の正式なLICENSE/NOTICEを取得して追加する必要があることを示します。

| 同梱バイナリ群 | 用途・確認元 | ライセンス文書の状態 |
|---|---|---|
| SDL2.dll, SDL2_image.dll | Engine Simulator上流CMakeのSDL2/SDL2_image依存 | 要確認：提供ビルドに正式なバージョン・LICENSE本文なし |
| FFmpeg系（avcodec, avdevice, avfilter, avformat, avutil, swresample, swscale） | 音声・メディア処理 | 要確認：ビルドの構成（LGPL/GPL、外部codecを含むか）を確定できるNOTICEなし |
| libcurl, mbedcrypto | 通信・暗号 | 要確認：提供ビルドにバージョン・LICENSE本文なし |
| libpng, libjpeg, libtiff, libwebp, zlib | 画像圧縮・展開 | 要確認：提供ビルドにバージョン・LICENSE本文なし |
| libogg, libopus, libvorbis, libvorbisenc, libvorbisfile, libvpx, libx264 | 音声・動画codec | 要確認：codecごとの正確なビルド条件とNOTICEなし |
| D3DX/D3DCompiler/DXCompiler/DXIL、cmocka、lua51 | Windows/テスト/スクリプトRuntime | 要確認：提供ビルドに配布条件文書なし |

Engine Simulator上流README/CMakeではSDL2、SDL2_image、Boost、Flex/Bison等が開発依存として記載されていますが、提供されたビルドZIPのDLLについては、上記のとおり正確なバージョンとライセンスの対応表がありません。完全な再配布を行う前に、実際のビルド成果物の依存元・ビルドオプション・license packageを確定し、各ライセンス全文をこの配布物へ追加してください。これは未確認の依存ライセンスを完成扱いにしないための明示です。

なお、Runtime内には次のライセンス文書が既に含まれています。これらは削除・改変していません。

- `ThirdParty/EngineSimulatorRuntime/basic/fonts/josefin-sans/SIL Open Font License.txt`
- `ThirdParty/EngineSimulatorRuntime/basic/fonts/roboto/Apache License.txt`
