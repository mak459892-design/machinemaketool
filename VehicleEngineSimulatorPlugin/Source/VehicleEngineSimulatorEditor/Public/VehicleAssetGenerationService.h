#pragma once

#include "CoreMinimal.h"
#include "Kn5ConverterBridge.h"
#include "VehicleAssetGenerationService.generated.h"

USTRUCT(BlueprintType)
struct FVehicleAssetGenerationOptions
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    FKn5ConverterSettings ConverterSettings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    FString InputFolder;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    FString VehicleName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bGenerateStaticMeshes = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bGenerateSkinnedMesh = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bGenerateTextures = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bGenerateMaterialInstances = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bGenerateVehicleBlueprint = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bApplyLiveries = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bExportGlb = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bReuseExisting = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Generation")
    bool bNanite = false;
};

USTRUCT(BlueprintType)
struct FVehicleAssetGenerationResult
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    bool bCanRun = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    bool bProcessStarted = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    bool bExternalConversionCompleted = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    bool bUnrealAssetsGenerated = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    bool bRequiresUnrealEditorImport = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    int32 ReturnCode = INDEX_NONE;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    FString ConverterCommand;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    FString UnrealImportCommand;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    TArray<FString> GeneratedFeatureReport;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    TArray<FString> Errors;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Generation")
    TArray<FString> Warnings;
};

UCLASS()
class VEHICLEENGINESIMULATOREDITOR_API UVehicleAssetGenerationService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Generation")
    static FVehicleAssetGenerationResult BuildGenerationPlan(const FVehicleAssetGenerationOptions& Options);

    UFUNCTION(BlueprintCallable, Category="Vehicle Generation")
    static FVehicleAssetGenerationResult ExecuteConversion(const FVehicleAssetGenerationOptions& Options);
};
