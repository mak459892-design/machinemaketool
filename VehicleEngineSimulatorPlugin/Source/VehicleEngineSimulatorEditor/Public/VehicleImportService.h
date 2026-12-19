#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehicleImportService.generated.h"

USTRUCT(BlueprintType)
struct FVehicleImportSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    FString SourceFile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    FString DestinationFolder = TEXT("/Game/Vehicles");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bReuseExistingAssets = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bCreatePartsFromNodes = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bPreserveSourceNames = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bAdjustPivot = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bMirrorLeftRightParts = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bIncludeInactiveKn5Nodes = false;
};

USTRUCT(BlueprintType)
struct FVehicleImportAnalysis
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bSupported = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bCanImport = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    FString Format;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    FString NormalizedSourceFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    FString RecommendedDestination;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    int32 MeshCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    int32 SkinnedMeshCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    int32 MaterialCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Errors;
};

USTRUCT(BlueprintType)
struct FVehicleImportResult
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bAnalysisSucceeded = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bAssetsCreated = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    int32 ImportedAssetCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> ImportedAssetPaths;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Errors;
};

UCLASS()
class VEHICLEENGINESIMULATOREDITOR_API UVehicleImportService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static FVehicleImportAnalysis AnalyzeSource(const FVehicleImportSettings& Settings);

    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static FVehicleImportResult ImportSource(const FVehicleImportSettings& Settings);

    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static FVehicleImportResult ImportSourceToVehicle(UVehicleDataAsset* VehicleAsset, const FVehicleImportSettings& Settings);

    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static TArray<FVehicleImportResult> ImportSourcesToVehicle(UVehicleDataAsset* VehicleAsset, const TArray<FVehicleImportSettings>& Settings);

    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static int32 CreatePartsFromKn5(UVehicleDataAsset* VehicleAsset, const FString& SourceFile, bool bIncludeInactive, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Vehicle Import")
    static bool RecordImport(UVehicleDataAsset* VehicleAsset, const FVehicleImportSettings& Settings, const FVehicleImportAnalysis& Analysis);

    UFUNCTION(BlueprintPure, Category="Vehicle Import")
    static bool IsSupportedExtension(const FString& Filename);
};
