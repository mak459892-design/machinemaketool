#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehiclePhase5Data.h"
#include "VehicleManagementService.generated.h"

USTRUCT(BlueprintType)
struct FVehicleDatabaseQuery
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FString Text;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FString Manufacturer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    int32 ModelYear = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    TArray<FString> RequiredTags;
};

USTRUCT(BlueprintType)
struct FVehicleDependencyIssue
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dependencies")
    FString Subject;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dependencies")
    FString Message;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dependencies")
    bool bIsError = false;
};

USTRUCT(BlueprintType)
struct FVehiclePresetApplicationPlan
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preset")
    FName PresetId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preset")
    bool bCanApply = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preset")
    FString SourceAssetPath;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Preset")
    TArray<FString> Warnings;
};

USTRUCT(BlueprintType)
struct FVehicleTuningDiffEntry
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    FString PropertyName;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float BeforeValue = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float AfterValue = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehicleDamageRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
    FName PartId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
    float RemainingDurability = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
    bool bFailed = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
    bool bShouldDetach = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Damage")
    FString DamagedMaterialPath;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleManagementService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Database")
    static TArray<FVehicleDatabaseEntry> SearchDatabase(const UVehicleDatabaseAsset* Database, const FVehicleDatabaseQuery& Query);

    UFUNCTION(BlueprintCallable, Category="Vehicle Dependencies")
    static bool ValidateDependencies(const UVehicleDataAsset* VehicleAsset, TArray<FVehicleDependencyIssue>& OutIssues);

    UFUNCTION(BlueprintCallable, Category="Vehicle Preset")
    static FVehiclePresetApplicationPlan BuildPresetApplicationPlan(const UVehicleDataAsset* VehicleAsset, FName PresetId);

    UFUNCTION(BlueprintCallable, Category="Vehicle Tuning")
    static TArray<FVehicleTuningDiffEntry> BuildTuningDiff(const FVehicleTuningVariant& Variant);

    UFUNCTION(BlueprintCallable, Category="Vehicle Damage")
    static FVehicleDamageRuntimeState EvaluateDamage(const UVehicleDataAsset* VehicleAsset, FName PartId, float DamageAmount);

    static UVehicleDataAsset* DuplicateVehicleAsset(const UVehicleDataAsset* Source, UObject* Outer, FName NewName);
};
