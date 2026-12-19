#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"

struct FVehicleDataValidationResult
{
    bool bValid = true;
    TArray<FString> Errors;
    TArray<FString> Warnings;
};

class VEHICLEENGINESIMULATORRUNTIME_API FVehicleDataValidator
{
public:
    static FVehicleDataValidationResult Validate(const UVehicleDataAsset& Asset);
};
