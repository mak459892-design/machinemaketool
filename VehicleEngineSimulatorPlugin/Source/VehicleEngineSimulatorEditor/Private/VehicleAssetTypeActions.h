#pragma once

#include "AssetTypeActions_Base.h"

class FVehicleAssetTypeActions : public FAssetTypeActions_Base
{
public:
    virtual FText GetName() const override { return NSLOCTEXT("VehicleEditor", "VehicleAssetName", "Vehicle Data Asset"); }
    virtual FColor GetTypeColor() const override { return FColor(40, 120, 220); }
    virtual UClass* GetSupportedClass() const override;
    virtual uint32 GetCategories() override { return EAssetTypeCategories::Physics; }
    virtual void OpenAssetEditor(const TArray<UObject*>& InObjects, TSharedPtr<IToolkitHost> EditWithinLevelEditor) override;
};
