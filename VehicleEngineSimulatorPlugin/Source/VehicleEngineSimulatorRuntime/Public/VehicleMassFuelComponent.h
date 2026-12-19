#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VehicleDataTypes.h"
#include "VehicleMassFuelComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVehicleMassStateChanged, const FVehicleMassState&, NewState);

UCLASS(ClassGroup=(Vehicle), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleMassFuelComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UVehicleMassFuelComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Mass")
    float BaseDryMassKg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Mass")
    FVector BaseCenterOfMass = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Mass")
    TArray<FVehicleMassElement> MassElements;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel")
    TArray<FFuelTankDefinition> FuelTanks;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Mass")
    FVehicleMassState CurrentMassState;

    UPROPERTY(BlueprintAssignable, Category="Vehicle Mass")
    FOnVehicleMassStateChanged OnMassStateChanged;

    UFUNCTION(BlueprintCallable, Category="Fuel")
    float ConsumeFuel(float Liters);

    UFUNCTION(BlueprintCallable, Category="Fuel")
    bool SetFuelLiters(int32 TankIndex, float Liters);

    UFUNCTION(BlueprintCallable, Category="Vehicle Mass")
    void RecalculateMassState();

    UFUNCTION(BlueprintPure, Category="Vehicle Mass")
    FVehicleMassState GetMassState() const { return CurrentMassState; }

protected:
    virtual void BeginPlay() override;

private:
    void NormalizeFuelTanks();
};
