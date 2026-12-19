#!/usr/bin/env python3
"""Phase 10 presentation and audio checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehiclePresentationService.h"
source = ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehiclePresentationService.cpp"
assert header.is_file() and source.is_file()
h = header.read_text(encoding="utf-8")
c = source.read_text(encoding="utf-8")
for needle in ("FVehicleSoundRuntimeValue", "FVehicleDashboardRuntimeValue", "FVehicleLiveryPlan", "NormalizePresentationData", "SampleAnimationTrack"):
    assert needle in h, f"missing API: {needle}"
for needle in ("Metallic", "bMirrorAcrossCenterline", "EngineSimulatorScriptFile", "Result.Blend", "WarningLight"):
    assert needle in c, f"missing implementation: {needle}"
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
assert "Phase 10：マテリアル、リバリー、サウンド、アニメーション" in roadmap
print("PHASE10 STATIC VALIDATION PASSED")
