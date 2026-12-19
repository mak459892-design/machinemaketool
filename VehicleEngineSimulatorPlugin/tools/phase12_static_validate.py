#!/usr/bin/env python3
"""Phase 12 quality and package checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehicleQualityService.h"
source = ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleQualityService.cpp"
assert header.is_file() and source.is_file()
h = header.read_text(encoding="utf-8")
c = source.read_text(encoding="utf-8")
for needle in ("EVehicleQualitySeverity", "FVehicleQualityReport", "FVehiclePackagePlan", "ValidateForExport", "BuildDeterministicFingerprint", "ValidateBatch"):
    assert needle in h, f"missing API: {needle}"
for needle in ("FVehicleExportService::ExportJson", "FCrc::StrCrc32", "LOD_UNVERIFIED", "COLLISION_UNVERIFIED", "VehiclePackageManifest-1"):
    assert needle in c, f"missing implementation: {needle}"
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
assert "Phase 12：出力、互換性、最適化、品質保証" in roadmap
print("PHASE12 STATIC VALIDATION PASSED")
