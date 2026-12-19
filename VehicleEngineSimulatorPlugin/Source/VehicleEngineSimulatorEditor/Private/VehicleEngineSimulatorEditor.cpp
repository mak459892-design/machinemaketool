#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "VehicleAssetTypeActions.h"

class FVehicleEngineSimulatorEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
        VehicleAssetActions = MakeShared<FVehicleAssetTypeActions>();
        AssetTools.RegisterAssetTypeActions(VehicleAssetActions.ToSharedRef());
    }

    virtual void ShutdownModule() override
    {
        if (FModuleManager::Get().IsModuleLoaded(TEXT("AssetTools")) && VehicleAssetActions.IsValid())
        {
            IAssetTools& AssetTools = FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
            AssetTools.UnregisterAssetTypeActions(VehicleAssetActions.ToSharedRef());
        }
        VehicleAssetActions.Reset();
    }

private:
    TSharedPtr<FVehicleAssetTypeActions> VehicleAssetActions;
};

IMPLEMENT_MODULE(FVehicleEngineSimulatorEditorModule, VehicleEngineSimulatorEditor)
