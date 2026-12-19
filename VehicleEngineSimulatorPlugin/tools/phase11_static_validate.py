#!/usr/bin/env python3
"""Phase 11 management and dependency checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehicleManagementService.h"
source = ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleManagementService.cpp"
assert header.is_file() and source.is_file()
h = header.read_text(encoding="utf-8")
c = source.read_text(encoding="utf-8")
for needle in ("FVehicleDatabaseQuery", "FVehicleDependencyIssue", "FVehiclePresetApplicationPlan", "FVehicleDamageRuntimeState", "SearchDatabase", "DuplicateVehicleAsset"):
    assert needle in h, f"missing API: {needle}"
for needle in ("HasAllTags", "ValidateDependencies", "BuildPresetApplicationPlan", "EvaluateDamage", "DuplicateObject"):
    assert needle in c, f"missing implementation: {needle}"
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
assert "Phase 11：データベース、プリセット、依存関係、破損" in roadmap
print("PHASE11 STATIC VALIDATION PASSED")
