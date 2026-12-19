#pragma once

#include "CoreMinimal.h"
#include "VehiclePhase4Data.generated.h"

USTRUCT(BlueprintType)
struct FTelemetrySample
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    float TimeSeconds = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    float SpeedKph = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    float EngineRpm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    int32 Gear = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    float Throttle = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    float Brake = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FVector VehicleVelocity = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FRotator VehicleRotation = FRotator::ZeroRotator;
};

USTRUCT(BlueprintType)
struct FTelemetryRecording
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FName RecordingName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    TArray<FTelemetrySample> Samples;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    bool bIsPreviewOrDummyData = true;
};

USTRUCT(BlueprintType)
struct FSuspensionAnalysisSample
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Suspension Analysis")
    float TravelMeters = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Suspension Analysis")
    float CamberDegrees = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Suspension Analysis")
    float ToeDegrees = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Suspension Analysis")
    float RollCenterHeightMeters = 0.0f;
};

USTRUCT(BlueprintType)
struct FBrakeAnalysisResult
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Brake Analysis")
    float InitialSpeedKph = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Brake Analysis")
    float EstimatedStoppingDistanceMeters = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Brake Analysis")
    float FrontLoadRatio = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Brake Analysis")
    bool bIsSimplifiedEstimate = true;
};

USTRUCT(BlueprintType)
struct FAeroSweepSample
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Aero Analysis")
    float SpeedKph = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Aero Analysis")
    float DownforceNewton = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Aero Analysis")
    float DragNewton = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehicleComparisonSnapshot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Comparison")
    FName VehicleId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Comparison")
    float MassKg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Comparison")
    float PeakPowerKw = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Comparison")
    float PeakTorqueNm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Comparison")
    float DragCoefficient = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehicleTuningVariant
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    FName VariantName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    FString ParentAssetPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    float EnginePowerMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    float FinalDriveMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    float SuspensionRateMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tuning")
    float TireGripMultiplier = 1.0f;
};
