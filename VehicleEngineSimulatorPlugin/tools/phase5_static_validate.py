#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
data = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase5Data.h').read_text()
export = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Private/VehicleExportService.cpp').read_text()
for token in ['FVehiclePresetReference', 'FVehicleDamageDefinition', 'FVehicleExportOptions', 'FVehicleOptimizationReport', 'UVehicleDatabaseAsset']:
    assert token in data, token
for token in ['ExportJson', 'BuildOptimizationReport', 'damage_definitions', 'tuning_variants']:
    assert token in export, token
print('PHASE5 STATIC VALIDATION PASSED')
