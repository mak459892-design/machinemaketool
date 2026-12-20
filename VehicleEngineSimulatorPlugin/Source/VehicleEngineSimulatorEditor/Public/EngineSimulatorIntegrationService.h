#pragma once

#include "CoreMinimal.h"
#include "EngineSimulatorResultImporter.h"
#include "VehicleDataTypes.h"
#include "EngineSimulatorIntegrationService.generated.h"

USTRUCT(BlueprintType)
struct FEngineSimulatorExportResult
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    bool bSucceeded = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString GeneratedScriptFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString GeneratedMainFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> SupportedParameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> UnsupportedParameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> Errors;
};

USTRUCT(BlueprintType)
struct FEngineSimulatorRuntimeStatus
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    bool bRunning = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    bool bRuntimeDetected = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString RuntimeRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString ReviewRuntimeRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString LoadedMainFile;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString LoadedEngineScript;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString SyncState;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString ProcessState;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString LastError;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> Warnings;
};

USTRUCT(BlueprintType)
struct FEngineSimulatorAudioImportResult
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    bool bSucceeded = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> ImportedAssetPaths;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    TArray<FString> Errors;
};

UCLASS()
class VEHICLEENGINESIMULATOREDITOR_API UEngineSimulatorIntegrationService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorExportResult ExportForReview(UVehicleDataAsset* VehicleAsset, const FString& ReviewDirectory, bool bSaveAsReviewFile);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorExportResult SaveReviewCopy(UVehicleDataAsset* VehicleAsset, const FString& DestinationDirectory);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorExportResult OpenInEngineSimulator(UVehicleDataAsset* VehicleAsset, const FString& ReviewDirectory);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorRuntimeStatus GetRuntimeStatus(const UVehicleDataAsset* VehicleAsset);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static bool ReloadLatestReview(UVehicleDataAsset* VehicleAsset, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static bool TerminateEngineSimulator(FString& OutError);

    static bool ImportEngineSimulatorResultCsv(UVehicleDataAsset* VehicleAsset, const FString& CsvFile, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static bool ImportLatestEngineSimulatorResult(UVehicleDataAsset* VehicleAsset, const FString& SearchRoot, FString& OutError);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorAudioImportResult ImportEngineSimulatorAudioAssets(UVehicleDataAsset* VehicleAsset, const FString& DestinationFolder);
};
