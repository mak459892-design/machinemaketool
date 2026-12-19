#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = (ROOT / 'Source/VehicleEngineSimulatorEditor/Public/VehicleAssetGenerationService.h').read_text()
source = (ROOT / 'Source/VehicleEngineSimulatorEditor/Private/VehicleAssetGenerationService.cpp').read_text()
for token in ['FVehicleAssetGenerationOptions', 'bGenerateStaticMeshes', 'bGenerateSkinnedMesh', 'bGenerateTextures', 'bGenerateMaterialInstances', 'bGenerateVehicleBlueprint', 'bApplyLiveries', 'bExportGlb', 'bUnrealAssetsGenerated', 'bRequiresUnrealEditorImport']:
    assert token in header, token
for token in ['BuildGenerationPlan', 'ExecuteConversion', 'CreateProc', 'UnrealImportCommand', 'bExternalConversionCompleted', 'Unreal Assets were not generated']:
    assert token in source, token
print('ASSET GENERATION STATIC VALIDATION PASSED')
