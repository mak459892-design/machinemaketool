#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
required = [
    "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase3Data.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleImportInspector.h",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleImportInspector.cpp",
]
for relative in required:
    assert (ROOT / relative).is_file(), relative
phase3 = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase3Data.h").read_text()
for item in ["FOrthographicReference", "FSuspensionGeometryDefinition", "FMaterialSlotData", "FLiveryLayerData", "FAnimationTrackData", "FSoundChannelData", "FDashboardElementData", "FKn5CapabilityReport"]:
    assert item in phase3, item
inspector = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleImportInspector.cpp").read_text()
assert "InspectKn5" in inspector
assert "no mesh or material data is inferred" in inspector
print("PHASE3 STATIC VALIDATION PASSED")
