#!/usr/bin/env python3
"""Phase 7 import pipeline checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
checks = {
    "Source/VehicleEngineSimulatorEditor/Public/VehicleImportService.h": [
        "FVehicleImportSettings", "FVehicleImportAnalysis", "UVehicleImportService", "RecordImport"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleImportService.cpp": [
        "FKn5Reader::ReadFile", "Protected or encrypted KN5", "FBX", "OBJ", "glTF", "GLB"
    ],
}
for relative, needles in checks.items():
    path = ROOT / relative
    assert path.is_file(), f"missing file: {relative}"
    text = path.read_text(encoding="utf-8")
    for needle in needles:
        assert needle in text, f"missing {needle}: {relative}"

assert "VehicleAssetGenerationService" in (ROOT / "Source/VehicleEngineSimulatorEditor/Public/VehicleAssetGenerationService.h").read_text(encoding="utf-8")
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
for needle in ("Phase 7：モデルインポートとパーツ制作", "KN5ネイティブReaderのEditor接続", "保護・暗号化KN5を拒否"):
    assert needle in roadmap
print("PHASE7 STATIC VALIDATION PASSED")
