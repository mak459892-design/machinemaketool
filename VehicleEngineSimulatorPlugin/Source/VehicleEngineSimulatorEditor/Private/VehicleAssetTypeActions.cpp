#include "VehicleAssetTypeActions.h"
#include "VehicleAssetEditorToolkit.h"
#include "VehicleDataTypes.h"

UClass* FVehicleAssetTypeActions::GetSupportedClass() const
{
    return UVehicleDataAsset::StaticClass();
}

void FVehicleAssetTypeActions::OpenAssetEditor(const TArray<UObject*>& InObjects, TSharedPtr<IToolkitHost> EditWithinLevelEditor)
{
    EToolkitMode::Type Mode = EditWithinLevelEditor.IsValid() ? EToolkitMode::WorldCentric : EToolkitMode::Standalone;
    for (UObject* Object : InObjects)
    {
        if (UVehicleDataAsset* Asset = Cast<UVehicleDataAsset>(Object))
        {
            TSharedRef<FVehicleAssetEditorToolkit> Editor = MakeShared<FVehicleAssetEditorToolkit>();
            Editor->Initialize(Mode, EditWithinLevelEditor, Asset);
        }
    }
}
