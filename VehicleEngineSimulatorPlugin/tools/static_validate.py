#!/usr/bin/env python3
from pathlib import Path
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
errors = []

plugin = ROOT / "VehicleEngineSimulator.uplugin"
try:
    data = json.loads(plugin.read_text())
except Exception as exc:
    errors.append(f"uplugin JSON is invalid: {exc}")
else:
    names = {m.get("Name") for m in data.get("Modules", [])}
    if names != {"VehicleEngineSimulatorRuntime", "VehicleEngineSimulatorEditor"}:
        errors.append(f"unexpected module set: {sorted(names)}")

required = [
    "Source/VehicleEngineSimulatorRuntime/VehicleEngineSimulatorRuntime.Build.cs",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleDataTypes.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleMassFuelComponent.h",
    "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorBridge.h",
    "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorScriptAnalyzer.h",
    "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorResultImporter.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleAuthoringData.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehiclePerformanceCalculator.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleImportReport.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase3Data.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleImportInspector.h",
    "Source/VehicleEngineSimulatorRuntime/Public/Kn5ConverterBridge.h",
    "Source/VehicleEngineSimulatorRuntime/Public/Kn5Reader.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase4Data.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleAnalysisCalculator.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase5Data.h",
    "Source/VehicleEngineSimulatorRuntime/Public/VehicleExportService.h",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleMassFuelComponent.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorBridge.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorScriptAnalyzer.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorResultImporter.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehiclePerformanceCalculator.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleImportInspector.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/Kn5ConverterBridge.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/Kn5Reader.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleAnalysisCalculator.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleExportService.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleDataValidator.cpp",
    "Source/VehicleEngineSimulatorEditor/Public/VehicleAssetGenerationService.h",
    "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetGenerationService.cpp",
    "Source/VehicleEngineSimulatorEditor/Public/EngineSimulatorIntegrationService.h",
    "Source/VehicleEngineSimulatorEditor/Private/EngineSimulatorIntegrationService.cpp",
    "ThirdParty/EngineSimulatorRuntime/bin/engine-sim-app.exe",
    "ThirdParty/EngineSimulatorRuntime/assets/main.mr",
    "Resources/engine_sim_vehicle_template.mr",
]
for relative in required:
    if not (ROOT / relative).is_file():
        errors.append(f"missing required file: {relative}")

mass_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleMassFuelComponent.cpp").read_text()
for invariant in ["GetFuelMassKg", "FuelCenterOfMass", "TankLocalPosition", "CurrentMassState.CenterOfMass", "OnMassStateChanged.Broadcast"]:
    if invariant not in mass_cpp:
        errors.append(f"fuel/CoM invariant missing: {invariant}")

bridge_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/EngineSimulatorBridge.h").read_text()
if "ScriptFile" not in bridge_h or "EngineNode" not in bridge_h:
    errors.append("Engine Simulator source contract is incomplete")
if "CalculateOutputSummary" not in bridge_h or "RecalculateOutputCurve" not in bridge_h:
    errors.append("engine output provenance contract is incomplete")

authoring_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehicleAuthoringData.h").read_text()
for invariant in ["FTransmissionData", "FSuspensionCornerData", "FTireData", "FBrakeData", "FAerodynamicsData", "FVehiclePartData", "FTelemetryChannel"]:
    if invariant not in authoring_h:
        errors.append(f"authoring data invariant missing: {invariant}")

calculator_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehiclePerformanceCalculator.cpp").read_text()
for invariant in ["CalculateWheelTorque", "CalculateVehicleSpeedKph", "CalculateAerodynamicForces", "EstimateBrakingDistanceM"]:
    if invariant not in calculator_cpp:
        errors.append(f"performance calculator invariant missing: {invariant}")

phase3_h = (ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase3Data.h").read_text()
for invariant in ["FOrthographicReference", "FSuspensionGeometryDefinition", "FMaterialSlotData", "FLiveryLayerData", "FAnimationTrackData", "FSoundChannelData", "FDashboardElementData", "FKn5CapabilityReport"]:
    if invariant not in phase3_h:
        errors.append(f"phase3 data invariant missing: {invariant}")

inspector_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleImportInspector.cpp").read_text()
if "InspectKn5" not in inspector_cpp or "no mesh or material data is inferred" not in inspector_cpp:
    errors.append("KN5 technical-validation boundary is incomplete")

bridge_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/Kn5ConverterBridge.cpp").read_text()
for invariant in ["ValidateSettings", "BuildTrackConvertCommand", "BuildUnrealImportCommand", "kn5conv.py"]:
    if invariant not in bridge_cpp:
        errors.append(f"KN5 converter bridge invariant missing: {invariant}")

reader_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/Kn5Reader.cpp").read_text()
for invariant in ["sc6969", "__AC_SHADERS_PATCH_KN5ENC", "ReadNode", "TextureCount", "MaterialCount"]:
    if invariant not in reader_cpp:
        errors.append(f"native KN5 reader invariant missing: {invariant}")

analysis_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleAnalysisCalculator.cpp").read_text()
for invariant in ["EstimateBraking", "SweepAerodynamics", "SampleSuspension", "bIsSimplifiedEstimate"]:
    if invariant not in analysis_cpp:
        errors.append(f"phase4 analysis invariant missing: {invariant}")

export_cpp = (ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehicleExportService.cpp").read_text()
for invariant in ["ExportJson", "BuildOptimizationReport", "damage_definitions", "tuning_variants"]:
    if invariant not in export_cpp:
        errors.append(f"phase5 export invariant missing: {invariant}")

integration_cpp = (ROOT / "Source/VehicleEngineSimulatorEditor/Private/EngineSimulatorIntegrationService.cpp").read_text()
for invariant in ["CopyDirectoryContents", "FindFilesRecursive", "main.mr", "CreateProc", "TerminateProc", "formal asset unchanged"]:
    if invariant not in integration_cpp:
        errors.append(f"Engine Simulator integration invariant missing: {invariant}")

if errors:
    print("STATIC VALIDATION FAILED")
    print("\n".join(f"- {e}" for e in errors))
    sys.exit(1)

print("STATIC VALIDATION PASSED")
print(f"Plugin: {plugin}")
print("Checked: module metadata, required files, authoring data, performance formulas, Engine Simulator source contract, fuel mass and center-of-mass invariants")
