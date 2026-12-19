#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Private/VehicleExportService.cpp').read_text()
assert 'FJsonSerializer::Serialize' in source
assert 'SaveStringToFile' in source
assert 'Recommendations.Add' in source
print('PHASE5 EXPORT STATIC VALIDATION PASSED')
