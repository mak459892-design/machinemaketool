#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VehicleDataTypes.h"
#include "VehicleMassFuelComponent.h"
#include "EngineSimulatorBridge.h"
#include "VehiclePhysicsAdapter.generated.h"

UENUM(BlueprintType)
enum class EVehiclePhysicsStateSource : uint8
{
    Preview,
    Estimate,
    Simulation,
    Recorded
};

UENUM(BlueprintType)
enum class EVehicleFuelConsumptionSource : uint8
{
    Unknown,
    EngineSimulatorMeasured,
    MachineMakeEstimated
};

USTRUCT(BlueprintType)
struct FVehicleControlInput
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Input", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Throttle = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Input", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Brake = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Input", meta=(ClampMin="-1.0", ClampMax="1.0"))
    float Steering = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Input")
    int32 Gear = 1;
};

USTRUCT(BlueprintType)
struct FVehiclePhysicsState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    EVehiclePhysicsStateSource Source = EVehiclePhysicsStateSource::Estimate;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float SpeedMetersPerSecond = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float EngineRpm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float EngineTorqueNm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float DriveForceNewtons = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float LongitudinalAcceleration = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    int32 Gear = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    FVector CenterOfMass = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float TotalMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    float FuelConsumptionLitersPerSecond = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    EVehicleFuelConsumptionSource FuelConsumptionSource = EVehicleFuelConsumptionSource::Unknown;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle State")
    bool bGroundContact = false;
};

USTRUCT(BlueprintType)
struct FVehiclePhysicsAdapterSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ClampMin="0.01"))
    float DrivenWheelRadiusMeters = 0.33f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ClampMin="0.0", ClampMax="1.0"))
    float DrivetrainEfficiency = 0.88f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ClampMin="0.0"))
    float RollingResistanceCoefficient = 0.015f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ClampMin="0.0"))
    float FuelConsumptionLitersPerSecondAtFullThrottle = 0.08f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ClampMin="0.0"))
    float FuelConsumptionLitersPerSecondAtIdle = 0.01f;
};

class VEHICLEENGINESIMULATORRUNTIME_API IVehiclePhysicsBackendAdapter
{
public:
    virtual ~IVehiclePhysicsBackendAdapter() = default;
    virtual FName GetBackendName() const = 0;
    virtual bool IsAvailable() const = 0;
    virtual bool SubmitState(const FVehiclePhysicsState& State) = 0;
};

UCLASS(ClassGroup=(Vehicle), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class VEHICLEENGINESIMULATORRUNTIME_API UVehiclePhysicsAdapterComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UVehiclePhysicsAdapterComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Physics")
    TObjectPtr<UVehicleDataAsset> VehicleAsset = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Physics")
    FVehiclePhysicsAdapterSettings Settings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Physics")
    bool bUseEstimateBackend = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle Physics")
    FVehiclePhysicsState CurrentState;

    UFUNCTION(BlueprintCallable, Category="Vehicle Physics")
    void SetControlInput(const FVehicleControlInput& InInput);

    UFUNCTION(BlueprintCallable, Category="Vehicle Physics")
    void SimulateStep(float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category="Vehicle Physics")
    void ResetSimulation();

    UFUNCTION(BlueprintPure, Category="Vehicle Physics")
    FVehiclePhysicsState GetPhysicsState() const { return CurrentState; }

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    void ConfigureFromAsset();
    void EnsureMassComponent();
    float GetGearRatio(int32 Gear) const;

    UPROPERTY()
    TObjectPtr<UVehicleMassFuelComponent> MassFuelComponent = nullptr;

    UPROPERTY()
    TObjectPtr<UEngineSimulatorBridge> EngineBridge = nullptr;

    FVehicleControlInput ControlInput;
};
