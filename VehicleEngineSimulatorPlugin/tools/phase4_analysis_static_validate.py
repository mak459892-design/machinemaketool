#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Private/VehicleAnalysisCalculator.cpp').read_text()
assert 'FVehiclePerformanceCalculator::EstimateBrakingDistanceM' in source
assert 'FVehiclePerformanceCalculator::CalculateAerodynamicForces' in source
assert 'This is a clearly-labelled first-order preview' in source
print('PHASE4 ANALYSIS STATIC VALIDATION PASSED')
