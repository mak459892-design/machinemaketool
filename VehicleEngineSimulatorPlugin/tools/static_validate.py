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
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleMassFuelComponent.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/EngineSimulatorBridge.cpp",
    "Source/VehicleEngineSimulatorRuntime/Private/VehicleDataValidator.cpp",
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

if errors:
    print("STATIC VALIDATION FAILED")
    print("\n".join(f"- {e}" for e in errors))
    sys.exit(1)

print("STATIC VALIDATION PASSED")
print(f"Plugin: {plugin}")
print("Checked: module metadata, required files, Engine Simulator source contract, fuel mass and center-of-mass invariants")
