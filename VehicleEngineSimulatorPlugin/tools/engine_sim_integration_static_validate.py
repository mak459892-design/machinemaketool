#!/usr/bin/env python3
"""Static contract checks for the attached Engine Simulator integration."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
data = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehicleDataTypes.h").read_text(encoding="utf-8")
bridge_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorBridge.h").read_text(encoding="utf-8")
bridge_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorBridge.cpp").read_text(encoding="utf-8")
analyzer_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorScriptAnalyzer.h").read_text(encoding="utf-8")
analyzer_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorScriptAnalyzer.cpp").read_text(encoding="utf-8")
importer_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorResultImporter.h").read_text(encoding="utf-8")
importer_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorResultImporter.cpp").read_text(encoding="utf-8")
export = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleExportService.cpp").read_text(encoding="utf-8")
header = (ROOT / "Source/VehicleEngineSimulatorEditor/Public/EngineSimulatorIntegrationService.h").read_text(encoding="utf-8")
source = (ROOT / "Source/VehicleEngineSimulatorEditor/Private/EngineSimulatorIntegrationService.cpp").read_text(encoding="utf-8")
toolkit = (ROOT / "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetEditorToolkit.cpp").read_text(encoding="utf-8")
build = (ROOT / "Source/VehicleEngineSimulatorEditor/VehicleEngineSimulatorEditor.Build.cs").read_text(encoding="utf-8")

for needle in ("FEngineSimulatorAuthoringData", "EngineSimulatorRuntimeRoot", "EngineSimulatorLastExportPath", "EngineSimulatorSyncState"):
    assert needle in data, needle
for needle in ("EngineSimulatorSourceScript", "EngineSimulatorAnalysis", "EngineSimulatorAnalysisUtc"):
    assert needle in data, needle
for needle in ("EngineSimulatorResultImportPath", "EngineSimulatorResultImportUtc"):
    assert needle in data, needle
for needle in ("EEngineDataSource", "FEngineOutputSummary", "bUserEdited", "EngineOutputSummary"):
    assert needle in data, needle
for needle in ("CalculateOutputSummary", "RecalculateOutputCurve", "mixed_sources"):
    assert needle in bridge_h or needle in bridge_cpp or needle in export, needle
for needle in ("AnalyzeScriptText", "HasParameter", "bSyntaxValid", "UnsupportedParameters", "Unbalanced braces"):
    assert needle in analyzer_h or needle in analyzer_cpp, needle
for needle in ("ImportCsvText", "ApplyToAsset", "torque_nm", "power_kw", "bPowerColumnIgnoredAndRecomputed"):
    assert needle in importer_h or needle in importer_cpp, needle
for needle in ("engine_simulator_settings", "compression_ratio", "engine_simulator_sync_state", "engine_simulator_analysis_hash", "engine_simulator_analysis_unsupported_parameters", "engine_simulator_result_import_path", "imported_sound_wave_asset_paths"):
    assert needle in export, needle
for needle in ("ExportForReview", "SaveReviewCopy", "OpenInEngineSimulator", "GetRuntimeStatus", "ReloadLatestReview", "TerminateEngineSimulator", "ImportEngineSimulatorResultCsv", "ImportLatestEngineSimulatorResult", "ImportEngineSimulatorAudioAssets"):
    assert needle in header and needle in source, needle
for needle in ("main.mr", "CopyDirectoryContents", "FindFilesRecursive", "CreateProc", "TerminateProc", "UnsupportedParameters", "compression_ratio", "GReviewDirectory", "ProcessState", "AnalyzeScriptText", "syntax validation failed", "ImportAssets", "EngineSimulatorImpulseResponseFiles"):
    assert needle in source, needle
for needle in ("Engine Simulatorで開く", "現在の設定を書き出す", "最新設定で再読み込み", "確認用ファイルを保存", "Engine Simulatorの終了", "Engine Simulator計算CSVを取り込む", "最新のEngine Simulator計算結果を自動取込", "Engine Simulator WAVをSoundWave化"):
    assert needle in toolkit, needle
assert "formal asset unchanged" in source
assert "GetBundledRuntimeRoot" in source
assert "Projects" in build
assert "DesktopPlatform" in build
assert (ROOT / "ThirdParty/EngineSimulatorRuntime/bin/engine-sim-app.exe").is_file()
assert (ROOT / "ThirdParty/EngineSimulatorRuntime/assets/main.mr").is_file()
license_text = (ROOT / "ThirdParty/EngineSimulatorRuntime/LICENSE").read_text(encoding="utf-8")
assert "Copyright 2022 AngeTheGreat (Ange Yaghi)" in license_text
assert "Permission is hereby granted" in license_text
assert "THE SOFTWARE IS PROVIDED \"AS IS\"" in license_text
assert (ROOT.parent / "ThirdPartyNotices.md").is_file()
assert "Engine Simulator" in (ROOT.parent / "ThirdPartyNotices.md").read_text(encoding="utf-8")
print("ENGINE SIMULATOR INTEGRATION STATIC VALIDATION PASSED")
