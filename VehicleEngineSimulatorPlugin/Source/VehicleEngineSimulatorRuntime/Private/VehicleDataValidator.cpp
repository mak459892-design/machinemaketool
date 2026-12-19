#include "VehicleDataValidator.h"

FVehicleDataValidationResult FVehicleDataValidator::Validate(const UVehicleDataAsset& Asset)
{
    FVehicleDataValidationResult Result;
    if (Asset.DataVersion <= 0)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("DataVersion must be greater than zero."));
    }
    if (Asset.BaseDryMassKg < 0.0f)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("BaseDryMassKg cannot be negative."));
    }
    if (Asset.bUseEngineSimulatorAudio && Asset.EngineSimulatorScriptFile.IsEmpty())
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("Engine Simulator audio is enabled but no .mr script is configured."));
    }
    if (Asset.bUseEngineSimulatorAudio && !Asset.EngineSimulatorScriptFile.EndsWith(TEXT(".mr")))
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("EngineSimulatorScriptFile must reference an Engine Simulator .mr script."));
    }
    if (Asset.EngineOutputCurve.Num() == 0)
    {
        Result.Warnings.Add(TEXT("Engine output curve is empty; output cannot be reflected in vehicle simulation."));
    }
    for (const FFuelTankDefinition& Tank : Asset.FuelTanks)
    {
        if (Tank.MaximumFuelLiters < 0.0f || Tank.FuelDensityKgPerLiter < 0.0f)
        {
            Result.bValid = false;
            Result.Errors.Add(TEXT("Fuel tank capacity and density cannot be negative."));
        }
        if (Tank.InitialFuelLiters > Tank.MaximumFuelLiters)
        {
            Result.bValid = false;
            Result.Errors.Add(TEXT("Initial fuel cannot exceed maximum fuel capacity."));
        }
    }
    if (Asset.Transmission.ForwardGearCount < 1)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("Transmission must define at least one forward gear."));
    }
    if (Asset.Transmission.GearRatios.Num() > 0 && Asset.Transmission.GearRatios.Num() != Asset.Transmission.ForwardGearCount)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("Gear ratio count must match ForwardGearCount."));
    }
    if (Asset.FrontTire.WidthMm <= 0.0f || Asset.RearTire.WidthMm <= 0.0f)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("Tire widths must be greater than zero."));
    }
    if (Asset.Aerodynamics.FrontalAreaM2 <= 0.0f)
    {
        Result.bValid = false;
        Result.Errors.Add(TEXT("Aerodynamic frontal area must be greater than zero."));
    }
    for (const FVehiclePartData& Part : Asset.Parts)
    {
        if (Part.PartId.IsNone())
        {
            Result.bValid = false;
            Result.Errors.Add(TEXT("Every vehicle part must have a PartId."));
        }
    }
    return Result;
}
