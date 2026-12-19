#include "VehiclePhysicsAdapter.h"

UVehiclePhysicsAdapterComponent::UVehiclePhysicsAdapterComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UVehiclePhysicsAdapterComponent::BeginPlay()
{
    Super::BeginPlay();
    EnsureMassComponent();
    ConfigureFromAsset();
    ResetSimulation();
    SetComponentTickEnabled(bUseEstimateBackend);
}

void UVehiclePhysicsAdapterComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (bUseEstimateBackend)
    {
        SimulateStep(DeltaTime);
    }
}

void UVehiclePhysicsAdapterComponent::EnsureMassComponent()
{
    if (!GetOwner())
    {
        return;
    }
    MassFuelComponent = GetOwner()->FindComponentByClass<UVehicleMassFuelComponent>();
    if (!MassFuelComponent)
    {
        MassFuelComponent = NewObject<UVehicleMassFuelComponent>(GetOwner(), TEXT("VehicleMassFuelComponent_Auto"));
        if (MassFuelComponent)
        {
            MassFuelComponent->RegisterComponent();
        }
    }
}

void UVehiclePhysicsAdapterComponent::ConfigureFromAsset()
{
    if (!VehicleAsset)
    {
        return;
    }
    if (MassFuelComponent)
    {
        MassFuelComponent->BaseDryMassKg = VehicleAsset->BaseDryMassKg;
        MassFuelComponent->BaseCenterOfMass = VehicleAsset->BaseCenterOfMass;
        MassFuelComponent->MassElements = VehicleAsset->MassElements;
        MassFuelComponent->FuelTanks = VehicleAsset->FuelTanks;
        MassFuelComponent->RecalculateMassState();
    }
    if (!EngineBridge)
    {
        EngineBridge = NewObject<UEngineSimulatorBridge>(this, TEXT("EngineSimulatorBridge_Runtime"));
    }
    if (EngineBridge)
    {
        FEngineSimulatorSource Source;
        Source.ScriptFile = VehicleAsset->EngineSimulatorScriptFile;
        Source.EngineNode = VehicleAsset->EngineSimulatorEngineNode;
        EngineBridge->Configure(Source, VehicleAsset->EngineOutputCurve);
    }
}

void UVehiclePhysicsAdapterComponent::SetControlInput(const FVehicleControlInput& InInput)
{
    ControlInput = InInput;
    ControlInput.Throttle = FMath::Clamp(ControlInput.Throttle, 0.0f, 1.0f);
    ControlInput.Brake = FMath::Clamp(ControlInput.Brake, 0.0f, 1.0f);
    ControlInput.Steering = FMath::Clamp(ControlInput.Steering, -1.0f, 1.0f);
}

float UVehiclePhysicsAdapterComponent::GetGearRatio(int32 Gear) const
{
    if (!VehicleAsset || Gear == 0)
    {
        return 0.0f;
    }
    if (Gear < 0)
    {
        return VehicleAsset->Transmission.ReverseRatio;
    }
    const int32 RatioIndex = Gear - 1;
    return VehicleAsset->Transmission.GearRatios.IsValidIndex(RatioIndex)
        ? VehicleAsset->Transmission.GearRatios[RatioIndex]
        : 0.0f;
}

void UVehiclePhysicsAdapterComponent::SimulateStep(float DeltaSeconds)
{
    if (!VehicleAsset || !MassFuelComponent || !EngineBridge || DeltaSeconds <= 0.0f)
    {
        return;
    }

    const float MassKg = FMath::Max(1.0f, MassFuelComponent->GetMassState().TotalMassKg);
    const float WheelRadius = FMath::Max(0.01f, Settings.DrivenWheelRadiusMeters);
    const float GearRatio = GetGearRatio(ControlInput.Gear);
    const float Speed = FMath::Max(0.0f, CurrentState.SpeedMetersPerSecond);
    const float RatioMagnitude = FMath::Abs(GearRatio * VehicleAsset->Transmission.FinalDriveRatio);
    const float WheelRpm = Speed / (2.0f * PI * WheelRadius) * 60.0f;
    const float EstimatedRpm = GearRatio == 0.0f ? 800.0f : FMath::Max(800.0f, WheelRpm * RatioMagnitude);

    float TorqueNm = 0.0f;
    float PowerKw = 0.0f;
    EngineBridge->GetTorqueAndPowerAtRPM(EstimatedRpm, TorqueNm, PowerKw);
    const float DriveDirection = GearRatio < 0.0f ? -1.0f : 1.0f;
    const float DriveForce = TorqueNm * GearRatio * VehicleAsset->Transmission.FinalDriveRatio * Settings.DrivetrainEfficiency / WheelRadius * ControlInput.Throttle;
    const float AirDrag = 0.5f * 1.225f * VehicleAsset->Aerodynamics.DragCoefficient * VehicleAsset->Aerodynamics.FrontalAreaM2 * Speed * Speed;
    const float RollingResistance = Settings.RollingResistanceCoefficient * MassKg * 9.81f;
    const float BrakeForce = ControlInput.Brake * MassKg * 9.81f * 1.2f;
    const float NetForce = DriveForce - (AirDrag + RollingResistance) * DriveDirection - BrakeForce * FMath::Sign(Speed > 0.01f ? Speed : DriveDirection);
    const float Acceleration = NetForce / MassKg;

    CurrentState.Source = EVehiclePhysicsStateSource::Estimate;
    CurrentState.EngineRpm = EstimatedRpm;
    CurrentState.EngineTorqueNm = TorqueNm;
    CurrentState.DriveForceNewtons = DriveForce;
    CurrentState.LongitudinalAcceleration = Acceleration;
    CurrentState.Gear = ControlInput.Gear;
    CurrentState.SpeedMetersPerSecond = FMath::Max(0.0f, Speed + Acceleration * DeltaSeconds);
    CurrentState.CenterOfMass = MassFuelComponent->GetMassState().CenterOfMass;
    CurrentState.TotalMassKg = MassFuelComponent->GetMassState().TotalMassKg;
    CurrentState.bGroundContact = true;

    const float PeakPowerKw = FMath::Max(1.0f, VehicleAsset->EngineOutputSummary.PeakPowerKw);
    const float NormalizedLoad = FMath::Clamp((PowerKw / PeakPowerKw) * ControlInput.Throttle, 0.0f, 1.0f);
    const float RedlineRpm = FMath::Max(1000.0f, VehicleAsset->EngineOutputSummary.MaximumRpm);
    const float NormalizedRpm = FMath::Clamp(EstimatedRpm / RedlineRpm, 0.0f, 1.0f);
    const float FuelRate = FMath::Max(0.0f, Settings.FuelConsumptionLitersPerSecondAtIdle)
        + FMath::Max(0.0f, Settings.FuelConsumptionLitersPerSecondAtFullThrottle - Settings.FuelConsumptionLitersPerSecondAtIdle)
        * FMath::Clamp(ControlInput.Throttle * (0.25f + 0.75f * NormalizedLoad) * (0.55f + 0.45f * NormalizedRpm), 0.0f, 1.0f);
    CurrentState.FuelConsumptionLitersPerSecond = FuelRate;
    CurrentState.FuelConsumptionSource = EVehicleFuelConsumptionSource::MachineMakeEstimated;
    MassFuelComponent->ConsumeFuel(FuelRate * DeltaSeconds);
    CurrentState.CenterOfMass = MassFuelComponent->GetMassState().CenterOfMass;
    CurrentState.TotalMassKg = MassFuelComponent->GetMassState().TotalMassKg;
}

void UVehiclePhysicsAdapterComponent::ResetSimulation()
{
    CurrentState = FVehiclePhysicsState();
    CurrentState.Source = EVehiclePhysicsStateSource::Estimate;
    CurrentState.Gear = ControlInput.Gear;
    if (MassFuelComponent)
    {
        MassFuelComponent->RecalculateMassState();
        CurrentState.CenterOfMass = MassFuelComponent->GetMassState().CenterOfMass;
        CurrentState.TotalMassKg = MassFuelComponent->GetMassState().TotalMassKg;
    }
}
