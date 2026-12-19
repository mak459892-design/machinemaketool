#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehiclePartEditingService.generated.h"

UCLASS()
class VEHICLEENGINESIMULATOREDITOR_API UVehiclePartEditingService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool AddPart(UVehicleDataAsset* VehicleAsset, FName PartId, FName ParentPartId, FName Category, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool RemovePart(UVehicleDataAsset* VehicleAsset, FName PartId, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool DuplicatePart(UVehicleDataAsset* VehicleAsset, FName SourcePartId, FName NewPartId, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool RenamePart(UVehicleDataAsset* VehicleAsset, FName OldPartId, FName NewPartId, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool SetParent(UVehicleDataAsset* VehicleAsset, FName PartId, FName NewParentPartId, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool SetVisibility(UVehicleDataAsset* VehicleAsset, FName PartId, bool bVisible, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Parts")
    static bool SetTransform(UVehicleDataAsset* VehicleAsset, FName PartId, const FTransform& LocalTransform, FString& OutError);
};
