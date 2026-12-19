#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
data = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Public/VehiclePhase4Data.h').read_text()
calc = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Private/VehicleAnalysisCalculator.cpp').read_text()
for token in ['FTelemetrySample', 'FTelemetryRecording', 'FSuspensionAnalysisSample', 'FBrakeAnalysisResult', 'FAeroSweepSample', 'FVehicleComparisonSnapshot', 'FVehicleTuningVariant']:
    assert token in data, token
for token in ['EstimateBraking', 'SweepAerodynamics', 'SampleSuspension', 'bIsSimplifiedEstimate']:
    assert token in calc, token
print('PHASE4 STATIC VALIDATION PASSED')
