#!/usr/bin/env python3
"""Phase 9 telemetry and tuning checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehicleTelemetryService.h"
source = ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleTelemetryService.cpp"
assert header.is_file() and source.is_file()
h = header.read_text(encoding="utf-8")
c = source.read_text(encoding="utf-8")
for needle in ("FTelemetryPlaybackState", "FTelemetryComparisonPoint", "FVehicleTuningEvaluation", "SampleAtTime", "CompareRecordings", "SaveRecordingToAsset"):
    assert needle in h, f"missing API: {needle}"
for needle in ("ValidateRecording", "FMath::Lerp", "PowerDeltaPercent", "BeginPlayback", "MarkPackageDirty"):
    assert needle in c, f"missing implementation: {needle}"
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
assert "Phase 9：テレメトリー、解析、比較、チューニングUI" in roadmap
print("PHASE9 STATIC VALIDATION PASSED")
