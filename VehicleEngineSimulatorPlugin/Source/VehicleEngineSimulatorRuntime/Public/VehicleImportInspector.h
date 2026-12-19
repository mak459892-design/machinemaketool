#pragma once

#include "CoreMinimal.h"
#include "VehicleImportReport.h"
#include "VehiclePhase3Data.h"

struct VEHICLEENGINESIMULATORRUNTIME_API FVehicleImportInspector
{
    static FVehicleImportReport Inspect(const FString& Filename, const TArray<uint8>& HeaderBytes);
    static FKn5CapabilityReport InspectKn5(const TArray<uint8>& HeaderBytes);
};
