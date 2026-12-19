#pragma once

#include "CoreMinimal.h"
#include "VehiclePhase5Data.generated.h"

USTRUCT(BlueprintType)
struct FVehiclePresetReference
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Preset")
    FName PresetId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Preset")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Preset")
    FString Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Preset")
    FString SourceAssetPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Preset")
    TArray<FString> Tags;
};

USTRUCT(BlueprintType)
struct FVehicleDamageDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
    FName PartId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage", meta=(ClampMin="0.0"))
    float Durability = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage", meta=(ClampMin="0.0"))
    float FailureThreshold = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
    bool bDetachOnFailure = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Damage")
    FString DamagedMaterialPath;
};

USTRUCT(BlueprintType)
struct FVehicleExportOptions
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Export")
    FString OutputFile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Export")
    bool bIncludeEngineOutput = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Export")
    bool bIncludeFuelAndMass = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Export")
    bool bIncludeTuningVariants = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Export")
    bool bPrettyPrint = true;
};

USTRUCT(BlueprintType)
struct FVehicleOptimizationReport
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Optimization")
    int32 PartCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Optimization")
    int32 MaterialCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Optimization")
    int32 TextureReferenceCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Optimization")
    int64 EstimatedTelemetrySamples = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Optimization")
    TArray<FString> Recommendations;
};

USTRUCT(BlueprintType)
struct FVehicleDatabaseEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FName VehicleId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FString AssetPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    FString Manufacturer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    int32 ModelYear = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Database")
    TArray<FString> Tags;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleDatabaseAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Database")
    TArray<FVehicleDatabaseEntry> Vehicles;
};
