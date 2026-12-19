#include "VehicleMassFuelComponent.h"

UVehicleMassFuelComponent::UVehicleMassFuelComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UVehicleMassFuelComponent::BeginPlay()
{
    Super::BeginPlay();
    NormalizeFuelTanks();
    RecalculateMassState();
}

void UVehicleMassFuelComponent::NormalizeFuelTanks()
{
    for (FFuelTankDefinition& Tank : FuelTanks)
    {
        Tank.Normalize();
        if (Tank.CurrentFuelLiters <= 0.0f && Tank.InitialFuelLiters > 0.0f)
        {
            Tank.CurrentFuelLiters = Tank.InitialFuelLiters;
        }
    }
}

float UVehicleMassFuelComponent::ConsumeFuel(float Liters)
{
    if (Liters <= 0.0f)
    {
        return 0.0f;
    }

    float Remaining = Liters;
    for (FFuelTankDefinition& Tank : FuelTanks)
    {
        const float Consumed = FMath::Min(Remaining, Tank.CurrentFuelLiters);
        Tank.CurrentFuelLiters -= Consumed;
        Remaining -= Consumed;
        if (Remaining <= KINDA_SMALL_NUMBER)
        {
            break;
        }
    }

    const float ConsumedTotal = Liters - Remaining;
    if (ConsumedTotal > 0.0f)
    {
        RecalculateMassState();
    }
    return ConsumedTotal;
}

bool UVehicleMassFuelComponent::SetFuelLiters(int32 TankIndex, float Liters)
{
    if (!FuelTanks.IsValidIndex(TankIndex))
    {
        return false;
    }

    FFuelTankDefinition& Tank = FuelTanks[TankIndex];
    Tank.CurrentFuelLiters = FMath::Clamp(Liters, 0.0f, Tank.MaximumFuelLiters);
    RecalculateMassState();
    return true;
}

void UVehicleMassFuelComponent::RecalculateMassState()
{
    float DryMass = FMath::Max(0.0f, BaseDryMassKg);
    FVector DryMoment = BaseCenterOfMass * DryMass;
    for (const FVehicleMassElement& Element : MassElements)
    {
        const float Mass = FMath::Max(0.0f, Element.MassKg);
        DryMass += Mass;
        DryMoment += Element.LocalCenterOfMass * Mass;
    }

    float FuelMass = 0.0f;
    FVector FuelMoment = FVector::ZeroVector;
    for (const FFuelTankDefinition& Tank : FuelTanks)
    {
        const float TankDryMass = FMath::Max(0.0f, Tank.TankDryMassKg);
        DryMass += TankDryMass;
        DryMoment += Tank.TankLocalPosition * TankDryMass;
        const float TankFuelMass = FMath::Max(0.0f, Tank.GetFuelMassKg());
        FuelMass += TankFuelMass;
        FuelMoment += Tank.TankLocalPosition * TankFuelMass;
    }

    const float TotalMass = DryMass + FuelMass;
    CurrentMassState.DryMassKg = DryMass;
    CurrentMassState.FuelMassKg = FuelMass;
    CurrentMassState.TotalMassKg = TotalMass;
    CurrentMassState.FuelCenterOfMass = FuelMass > KINDA_SMALL_NUMBER ? FuelMoment / FuelMass : FVector::ZeroVector;
    CurrentMassState.CenterOfMass = TotalMass > KINDA_SMALL_NUMBER ? (DryMoment + FuelMoment) / TotalMass : FVector::ZeroVector;
    OnMassStateChanged.Broadcast(CurrentMassState);
}
