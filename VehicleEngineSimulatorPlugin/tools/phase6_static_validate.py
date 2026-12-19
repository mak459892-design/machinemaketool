#!/usr/bin/env python3
"""Phase 6 editor foundation static checks; UE5.9 is not required."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
required = {
    "Source/VehicleEngineSimulatorEditor/Public/VehicleAssetEditorToolkit.h": [
        "FVehicleAssetEditorToolkit", "RegisterTabSpawners", "AddReferencedObjects"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetEditorToolkit.cpp": [
        "Initialize", "SpawnMainTab", "SpawnPartsTab", "SpawnDetailsTab", "SpawnValidationTab", "SVehiclePreviewViewport", "PreviewViewport"
    ],
    "Source/VehicleEngineSimulatorEditor/Public/VehiclePreviewViewport.h": [
        "SEditorViewport", "FPreviewScene", "RefreshPreview", "FocusVehicle"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehiclePreviewViewport.cpp": [
        "UStaticMesh", "USkeletalMesh", "PreviewScene.AddComponent", "SetComponentTransform", "SetVisibility"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetTypeActions.h": [
        "FVehicleAssetTypeActions", "GetSupportedClass", "OpenAssetEditor"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetTypeActions.cpp": [
        "UVehicleDataAsset::StaticClass", "FVehicleAssetEditorToolkit"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleEngineSimulatorEditor.cpp": [
        "RegisterAssetTypeActions", "UnregisterAssetTypeActions"
    ],
    "Source/VehicleEngineSimulatorEditor/Public/VehiclePartEditingService.h": [
        "AddPart", "RemovePart", "DuplicatePart", "RenamePart", "SetParent", "SetVisibility"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehiclePartEditingService.cpp": [
        "GetWorldTransform", "WouldCreateCycle", "GetRelativeTransform", "MarkPackageDirty"
    ],
    "Source/VehicleEngineSimulatorEditor/Public/VehicleAssetGenerationTask.h": [
        "UVehicleAssetGenerationTask", "Start", "Cancel", "OnProgress", "OnCompleted"
    ],
    "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetGenerationTask.cpp": [
        "EAsyncExecution::ThreadPool", "ReadPipe", "TerminateProc", "timed out", "CompleteOnGameThread"
    ],
}
for relative, needles in required.items():
    path = ROOT / relative
    text = path.read_text(encoding="utf-8")
    for needle in needles:
        assert needle in text, f"missing {needle}: {relative}"

build = (ROOT / "Source/VehicleEngineSimulatorEditor/VehicleEngineSimulatorEditor.Build.cs").read_text(encoding="utf-8")
assert '"AssetTools"' in build
assert '"EditorWidgets"' in build
assert '"InputCore"' in build
toolkit = (ROOT / "Source/VehicleEngineSimulatorEditor/Private/VehicleAssetEditorToolkit.cpp").read_text(encoding="utf-8")
assert "PreviewPlaceholder" not in toolkit
roadmap = (ROOT / "ROADMAP.md").read_text(encoding="utf-8")
for needle in ("専用Asset Editor", "3Dビューポート", "Undo／Redo"):
    assert needle in roadmap
print("PHASE6 STATIC VALIDATION PASSED")
