#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
header = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Public/Kn5Reader.h').read_text()
source = (ROOT / 'Source/VehicleEngineSimulatorRuntime/Private/Kn5Reader.cpp').read_text()
for token in ['FKn5Document', 'FKn5MaterialRecord', 'FKn5NodeRecord', 'FKn5Reader', 'Positions', 'Normals', 'UVs', 'Indices', 'LocalTransform']:
    assert token in header, token
for token in [
    'sc6969',
    '__AC_SHADERS_PATCH_KN5ENC',
    'ReadNode',
    'ReadVertexData',
    'ReadMatrix',
    'TextureCount',
    'MaterialCount',
    'MAX_int32',
    'MaxKn5FileBytes',
    'MaxTotalTextureBytes',
    'MaxTotalVertices',
    'MaxTotalIndices',
    'MaxHierarchyDepth',
    'FileSize',
    'ConsumeTextureBytes',
    'ConsumeGeometry',
    'ConsumeBoneCount',
    'ConsumeMaterialEntryCount',
    'FMath::IsFinite',
    'OutNode.Indices[Index] >= OutNode.VertexCount',
    'unknown node class',
    'unknown material ID',
    'unrecognized trailing bytes',
]:
    assert token in source, token
print('NATIVE KN5 READER STATIC VALIDATION PASSED')
