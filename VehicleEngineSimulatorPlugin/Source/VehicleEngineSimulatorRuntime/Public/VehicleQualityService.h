#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehiclePhase5Data.h"
#include "VehicleQualityService.generated.h"

UENUM(BlueprintType)
enum class EVehicleQualitySeverity : uint8
{
    Info,
    Warning,
    Error
};

USTRUCT(BlueprintType)
struct FVehicleQualityIssue
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    EVehicleQualitySeverity Severity = EVehicleQualitySeverity::Info;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    FString Code;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    FString Message;
};

USTRUCT(BlueprintType)
struct FVehicleQualitySettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="1"))
    int32 MaxPartCount = 1000;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="1"))
    int32 MaxMaterialSlotCount = 64;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality", meta=(ClampMin="1"))
    int64 MaxTelemetrySamples = 2000000;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality")
    bool bRequireResolvedPartAssets = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quality")
    bool bRequireEngineSimulatorReference = false;
};

USTRUCT(BlueprintType)
struct FVehicleQualityReport
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    bool bPassed = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    bool bHasWarnings = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    FString DeterministicFingerprint;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    int32 PartCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    int32 MaterialSlotCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    int64 TelemetrySampleCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quality")
    TArray<FVehicleQualityIssue> Issues;
};

USTRUCT(BlueprintType)
struct FVehiclePackagePlan
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    bool bCanExport = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    FString OutputDirectory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    FString JsonOutputFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    FString ManifestOutputFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    FString DeterministicFingerprint;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    TArray<FString> DependencyPaths;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Package")
    TArray<FVehicleQualityIssue> Issues;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleQualityService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Quality")
    static FVehicleQualityReport ValidateForExport(const UVehicleDataAsset* VehicleAsset, const FVehicleQualitySettings& Settings);

    UFUNCTION(BlueprintPure, Category="Vehicle Quality")
    static FString BuildDeterministicFingerprint(const UVehicleDataAsset* VehicleAsset);

    UFUNCTION(BlueprintCallable, Category="Vehicle Package")
    static FVehiclePackagePlan BuildPackagePlan(const UVehicleDataAsset* VehicleAsset, const FString& OutputDirectory, const FVehicleQualitySettings& Settings);

    UFUNCTION(BlueprintCallable, Category="Vehicle Package")
    static bool ExportJsonAndManifest(const UVehicleDataAsset* VehicleAsset, const FString& OutputDirectory, const FVehicleQualitySettings& Settings, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Quality")
    static TArray<FVehicleQualityReport> ValidateBatch(const TArray<UVehicleDataAsset*>& VehicleAssets, const FVehicleQualitySettings& Settings);
};
