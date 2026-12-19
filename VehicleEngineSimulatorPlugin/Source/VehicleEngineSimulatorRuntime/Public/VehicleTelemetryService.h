#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VehicleDataTypes.h"
#include "VehiclePhase4Data.h"
#include "VehicleTelemetryService.generated.h"

USTRUCT(BlueprintType)
struct FTelemetryPlaybackState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry")
    bool bPlaying = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry")
    float TimeSeconds = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry")
    FTelemetrySample CurrentSample;
};

USTRUCT(BlueprintType)
struct FTelemetryComparisonPoint
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry Comparison")
    float TimeSeconds = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry Comparison")
    float SpeedDeltaKph = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry Comparison")
    float RpmDelta = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry Comparison")
    float ThrottleDelta = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry Comparison")
    float BrakeDelta = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehicleTuningEvaluation
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    FName VariantName = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float BaselinePeakPowerKw = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float VariantPeakPowerKw = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float BaselineMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float VariantMassKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float PowerDeltaPercent = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    float MassDeltaKg = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tuning")
    TArray<FString> Assumptions;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleTelemetryService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Telemetry")
    static bool ValidateRecording(const FTelemetryRecording& Recording, TArray<FString>& OutWarnings, TArray<FString>& OutErrors);

    UFUNCTION(BlueprintPure, Category="Telemetry")
    static FTelemetrySample SampleAtTime(const FTelemetryRecording& Recording, float TimeSeconds);

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    static TArray<FTelemetryComparisonPoint> CompareRecordings(const FTelemetryRecording& Baseline, const FTelemetryRecording& Candidate, float SampleIntervalSeconds = 0.1f);

    UFUNCTION(BlueprintCallable, Category="Tuning")
    static FVehicleTuningEvaluation EvaluateTuningVariant(const UVehicleDataAsset* VehicleAsset, const FVehicleTuningVariant& Variant);

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    static bool SaveRecordingToAsset(UVehicleDataAsset* VehicleAsset, const FTelemetryRecording& Recording);
};

UCLASS(ClassGroup=(Vehicle), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class VEHICLEENGINESIMULATORRUNTIME_API UVehicleTelemetryRecorderComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UVehicleTelemetryRecorderComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    TObjectPtr<UVehicleDataAsset> VehicleAsset = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FName RecordingName = TEXT("Run");

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry")
    FTelemetryRecording ActiveRecording;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Telemetry")
    FTelemetryPlaybackState Playback;

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    void StartRecording();

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    bool StopRecording();

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    void CaptureSample(const FTelemetrySample& Sample);

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    void BeginPlayback();

    UFUNCTION(BlueprintCallable, Category="Telemetry")
    void StopPlayback();

protected:
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};
