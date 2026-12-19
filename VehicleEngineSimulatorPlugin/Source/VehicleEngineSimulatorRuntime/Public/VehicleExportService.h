#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehiclePhase5Data.h"

struct VEHICLEENGINESIMULATORRUNTIME_API FVehicleExportService
{
    static bool ExportJson(const UVehicleDataAsset& Asset, const FVehicleExportOptions& Options, FString& OutJson, FString& OutError);
    static FVehicleOptimizationReport BuildOptimizationReport(const UVehicleDataAsset& Asset);
};
