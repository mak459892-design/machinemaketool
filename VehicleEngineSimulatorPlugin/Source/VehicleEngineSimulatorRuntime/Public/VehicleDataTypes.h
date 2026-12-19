#pragma once

#include "CoreMinimal.h"
#include "VehicleAuthoringData.h"
#include "VehiclePhase3Data.h"
#include "VehiclePhase4Data.h"
#include "VehiclePhase5Data.h"
#include "EngineSimulatorScriptAnalyzer.h"
#include "KsRacingEngineAudioRuntime.h"
#include "VehicleDataTypes.generated.h"

UENUM(BlueprintType)
enum class EEngineDataSource : uint8
{
    Unknown,
    EngineSimulatorCalculated,
    MachineMakeEstimated,
    UserEdited
};

USTRUCT(BlueprintType)
struct FEngineOutputPoint
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Output", meta=(ClampMin="0.0"))
    float RPM = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Output", meta=(ClampMin="0.0"))
    float TorqueNm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float PowerKw = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Output")
    EEngineDataSource DataSource = EEngineDataSource::Unknown;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Output")
    bool bUserEdited = false;

    void RecalculatePower()
    {
        PowerKw = TorqueNm * RPM * 2.0f * PI / 60000.0f;
    }
};

USTRUCT(BlueprintType)
struct FEngineOutputSummary
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float PeakTorqueNm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float PeakTorqueRpm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float PeakPowerKw = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float PeakPowerRpm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float IdleRpm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    float MaximumRpm = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    EEngineDataSource Source = EEngineDataSource::Unknown;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    bool bContainsMixedSources = false;
};

USTRUCT(BlueprintType)
struct FVehicleMassElement
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mass")
    FName Id = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mass", meta=(ClampMin="0.0"))
    float MassKg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mass")
    FVector LocalCenterOfMass = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FFuelTankDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel", meta=(ClampMin="0.0"))
    float MaximumFuelLiters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel", meta=(ClampMin="0.0"))
    float InitialFuelLiters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel", meta=(ClampMin="0.0"))
    float FuelDensityKgPerLiter = 0.745f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel")
    FVector TankLocalPosition = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fuel", meta=(ClampMin="0.0"))
    float TankDryMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Fuel")
    float CurrentFuelLiters = 0.0f;

    void Normalize()
    {
        MaximumFuelLiters = FMath::Max(0.0f, MaximumFuelLiters);
        FuelDensityKgPerLiter = FMath::Max(0.0f, FuelDensityKgPerLiter);
        InitialFuelLiters = FMath::Clamp(InitialFuelLiters, 0.0f, MaximumFuelLiters);
        CurrentFuelLiters = FMath::Clamp(CurrentFuelLiters, 0.0f, MaximumFuelLiters);
    }

    float GetFuelMassKg() const { return CurrentFuelLiters * FuelDensityKgPerLiter; }
    float GetFullFuelMassKg() const { return MaximumFuelLiters * FuelDensityKgPerLiter; }
};

USTRUCT(BlueprintType)
struct FVehicleMassState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mass")
    float DryMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mass")
    float FuelMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mass")
    float TotalMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mass")
    FVector CenterOfMass = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mass")
    FVector FuelCenterOfMass = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FEngineSimulatorAuthoringData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FString EngineName = TEXT("Machine Make Engine");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="1"))
    int32 CylinderCount = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.1"))
    float BoreMillimeters = 86.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.1"))
    float StrokeMillimeters = 86.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="1.0"))
    float CompressionRatio = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.1"))
    float ConnectingRodLengthMillimeters = 140.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.0"))
    float CrankMassKg = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.0"))
    float FlywheelMassKg = 7.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="1.0"))
    float RedlineRpm = 7000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    TArray<int32> FiringOrder;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    bool bHasTurbocharger = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator", meta=(ClampMin="0.0"))
    float TurbochargerBoostKpa = 0.0f;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleDataAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vehicle")
    int32 DataVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vehicle")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mass", meta=(ClampMin="0.0"))
    float BaseDryMassKg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mass")
    FVector BaseCenterOfMass = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mass")
    TArray<FVehicleMassElement> MassElements;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Fuel")
    TArray<FFuelTankDefinition> FuelTanks;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    bool bUseEngineSimulatorAudio = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Engine Audio")
    FKsRacingEngineAudioData KsRacingEngineAudio;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString EngineSimulatorScriptFile;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString EngineSimulatorEngineNode;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FEngineSimulatorAuthoringData EngineSimulatorSettings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FString EngineSimulatorRuntimeRoot;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis", meta=(MultiLine=true))
    FString EngineSimulatorSourceScript;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FEngineSimulatorScriptAnalysis EngineSimulatorAnalysis;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString EngineSimulatorAnalysisUtc;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    FString EngineSimulatorResultImportPath;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    FString EngineSimulatorResultImportUtc;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString EngineSimulatorLastExportPath;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString EngineSimulatorLastExportUtc;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator")
    FString EngineSimulatorSyncState = TEXT("Not exported");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Engine Output")
    TArray<FEngineOutputPoint> EngineOutputCurve;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Output")
    FEngineOutputSummary EngineOutputSummary;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Powertrain")
    EVehicleDriveType DriveType = EVehicleDriveType::FR;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Powertrain")
    FTransmissionData Transmission;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Powertrain")
    FDifferentialData Differential;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Suspension")
    FSuspensionCornerData SuspensionFrontLeft;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Suspension")
    FSuspensionCornerData SuspensionFrontRight;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Suspension")
    FSuspensionCornerData SuspensionRearLeft;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Suspension")
    FSuspensionCornerData SuspensionRearRight;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tires")
    FTireData FrontTire;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tires")
    FTireData RearTire;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Brakes")
    FBrakeData FrontBrakes;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Brakes")
    FBrakeData RearBrakes;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Aerodynamics")
    FAerodynamicsData Aerodynamics;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parts")
    TArray<FVehiclePartData> Parts;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FVehicleImportRecord> ImportHistory;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Telemetry")
    TArray<FTelemetryChannel> TelemetryChannels;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="References")
    TArray<FOrthographicReference> OrthographicReferences;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Suspension Geometry")
    TArray<FSuspensionGeometryDefinition> SuspensionGeometry;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Materials")
    TArray<FMaterialSlotData> MaterialSlots;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Livery")
    TArray<FLiveryLayerData> LiveryLayers;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation")
    TArray<FAnimationTrackData> AnimationTracks;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound")
    TArray<FSoundChannelData> SoundChannels;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dashboard")
    TArray<FDashboardElementData> DashboardElements;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Telemetry")
    TArray<FTelemetryRecording> TelemetryRecordings;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tuning")
    TArray<FVehicleTuningVariant> TuningVariants;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Presets")
    TArray<FVehiclePresetReference> Presets;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Damage")
    TArray<FVehicleDamageDefinition> DamageDefinitions;
};
