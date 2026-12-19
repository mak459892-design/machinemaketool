#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"

struct VEHICLEENGINESIMULATORRUNTIME_API FEngineOutputImportResult
{
    bool bSucceeded = false;
    bool bPowerColumnIgnoredAndRecomputed = false;
    TArray<FEngineOutputPoint> Points;
    TArray<FString> Warnings;
    TArray<FString> Errors;
};

struct VEHICLEENGINESIMULATORRUNTIME_API FEngineSimulatorResultImporter
{
    // Imports an explicitly supplied CSV result. Required columns are rpm and torque_nm.
    // Power is always recomputed from RPM and torque; a supplied power column is not trusted.
    static FEngineOutputImportResult ImportCsvText(const FString& CsvText);

    // Applies only a successful Engine Simulator result import to the formal asset.
    static bool ApplyToAsset(UVehicleDataAsset& Asset, const FEngineOutputImportResult& ImportResult, FString& OutError);
};
