#!/usr/bin/env python3
"""Phase 8 physics adapter checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = ROOT / "Source/VehicleEngineSimulatorRuntime/Public/VehiclePhysicsAdapter.h"
source = ROOT / "Source/VehicleEngineSimulatorRuntime/Private/VehiclePhysicsAdapter.cpp"
for path in (header, source):
    assert path.is_file(), f"missing file: {path}"

h = header.read_text(encoding="utf-8")
c = source.read_text(encoding="utf-8")
for needle in ("EVehiclePhysicsStateSource", "IVehiclePhysicsBackendAdapter", "FVehicleControlInput", "SimulateStep", "CenterOfMass"):
    assert needle in h, f"missing header contract: {needle}"
for needle in ("ConfigureFromAsset", "EngineBridge->GetTorqueAndPowerAtRPM", "ConsumeFuel", "AirDrag", "DrivetrainEfficiency"):
    assert needle in c, f"missing implementation: {needle}"
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
assert "Phase 8：物理バックエンドと走行テスト" in roadmap
print("PHASE8 STATIC VALIDATION PASSED")
