#include "VehicleTelemetryService.h"

namespace
{
    float GetRecordingDuration(const FTelemetryRecording& Recording)
    {
        return Recording.Samples.Num() > 0 ? FMath::Max(0.0f, Recording.Samples.Last().TimeSeconds) : 0.0f;
    }

    float GetBaselineMassKg(const UVehicleDataAsset* Asset)
    {
        if (!Asset)
        {
            return 0.0f;
        }
        float Mass = FMath::Max(0.0f, Asset->BaseDryMassKg);
        for (const FVehicleMassElement& Element : Asset->MassElements)
        {
            Mass += FMath::Max(0.0f, Element.MassKg);
        }
        for (const FFuelTankDefinition& Tank : Asset->FuelTanks)
        {
            Mass += FMath::Max(0.0f, Tank.TankDryMassKg) + Tank.InitialFuelLiters * FMath::Max(0.0f, Tank.FuelDensityKgPerLiter);
        }
        return Mass;
    }
}

bool UVehicleTelemetryService::ValidateRecording(const FTelemetryRecording& Recording, TArray<FString>& OutWarnings, TArray<FString>& OutErrors)
{
    OutWarnings.Reset();
    OutErrors.Reset();
    if (Recording.RecordingName.IsNone())
    {
        OutWarnings.Add(TEXT("Recording has no name."));
    }
    if (Recording.Samples.Num() == 0)
    {
        OutErrors.Add(TEXT("Recording has no samples."));
        return false;
    }
    if (Recording.Samples.Num() == 1)
    {
        OutWarnings.Add(TEXT("Recording contains only one sample and cannot produce a meaningful graph."));
    }
    float PreviousTime = -KINDA_SMALL_NUMBER;
    for (const FTelemetrySample& Sample : Recording.Samples)
    {
        if (Sample.TimeSeconds < PreviousTime)
        {
            OutErrors.Add(TEXT("Telemetry sample times are not sorted in ascending order."));
            return false;
        }
        if (Sample.TimeSeconds < 0.0f)
        {
            OutErrors.Add(TEXT("Telemetry sample contains a negative time."));
            return false;
        }
        PreviousTime = Sample.TimeSeconds;
    }
    if (Recording.bIsPreviewOrDummyData)
    {
        OutWarnings.Add(TEXT("Recording is marked as Preview/Dummy data and must not be presented as measured simulation data."));
    }
    return true;
}

FTelemetrySample UVehicleTelemetryService::SampleAtTime(const FTelemetryRecording& Recording, float TimeSeconds)
{
    if (Recording.Samples.Num() == 0)
    {
        return FTelemetrySample();
    }
    const float Time = FMath::Max(0.0f, TimeSeconds);
    if (Time <= Recording.Samples[0].TimeSeconds)
    {
        return Recording.Samples[0];
    }
    for (int32 Index = 1; Index < Recording.Samples.Num(); ++Index)
    {
        const FTelemetrySample& A = Recording.Samples[Index - 1];
        const FTelemetrySample& B = Recording.Samples[Index];
        if (Time <= B.TimeSeconds)
        {
            const float Range = B.TimeSeconds - A.TimeSeconds;
            const float Alpha = Range > KINDA_SMALL_NUMBER ? (Time - A.TimeSeconds) / Range : 0.0f;
            FTelemetrySample Result;
            Result.TimeSeconds = Time;
            Result.SpeedKph = FMath::Lerp(A.SpeedKph, B.SpeedKph, Alpha);
            Result.EngineRpm = FMath::Lerp(A.EngineRpm, B.EngineRpm, Alpha);
            Result.Gear = Alpha < 0.5f ? A.Gear : B.Gear;
            Result.Throttle = FMath::Lerp(A.Throttle, B.Throttle, Alpha);
            Result.Brake = FMath::Lerp(A.Brake, B.Brake, Alpha);
            Result.VehicleVelocity = FMath::Lerp(A.VehicleVelocity, B.VehicleVelocity, Alpha);
            Result.VehicleRotation = FMath::Lerp(A.VehicleRotation, B.VehicleRotation, Alpha);
            return Result;
        }
    }
    return Recording.Samples.Last();
}

TArray<FTelemetryComparisonPoint> UVehicleTelemetryService::CompareRecordings(const FTelemetryRecording& Baseline, const FTelemetryRecording& Candidate, float SampleIntervalSeconds)
{
    TArray<FTelemetryComparisonPoint> Results;
    const float Interval = FMath::Max(0.001f, SampleIntervalSeconds);
    const float Duration = FMath::Min(GetRecordingDuration(Baseline), GetRecordingDuration(Candidate));
    const int32 Count = FMath::FloorToInt(Duration / Interval) + 1;
    Results.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float Time = FMath::Min(Duration, Index * Interval);
        const FTelemetrySample A = SampleAtTime(Baseline, Time);
        const FTelemetrySample B = SampleAtTime(Candidate, Time);
        FTelemetryComparisonPoint Point;
        Point.TimeSeconds = Time;
        Point.SpeedDeltaKph = B.SpeedKph - A.SpeedKph;
        Point.RpmDelta = B.EngineRpm - A.EngineRpm;
        Point.ThrottleDelta = B.Throttle - A.Throttle;
        Point.BrakeDelta = B.Brake - A.Brake;
        Results.Add(Point);
    }
    return Results;
}

FVehicleTuningEvaluation UVehicleTelemetryService::EvaluateTuningVariant(const UVehicleDataAsset* VehicleAsset, const FVehicleTuningVariant& Variant)
{
    FVehicleTuningEvaluation Result;
    Result.VariantName = Variant.VariantName;
    Result.BaselineMassKg = GetBaselineMassKg(VehicleAsset);
    Result.VariantMassKg = Result.BaselineMassKg;
    Result.BaselinePeakPowerKw = 0.0f;
    if (VehicleAsset)
    {
        for (const FEngineOutputPoint& Point : VehicleAsset->EngineOutputCurve)
        {
            Result.BaselinePeakPowerKw = FMath::Max(Result.BaselinePeakPowerKw, Point.PowerKw > 0.0f ? Point.PowerKw : Point.TorqueNm * Point.RPM * 2.0f * PI / 60000.0f);
        }
    }
    Result.VariantPeakPowerKw = Result.BaselinePeakPowerKw * FMath::Max(0.0f, Variant.EnginePowerMultiplier);
    Result.PowerDeltaPercent = Result.BaselinePeakPowerKw > KINDA_SMALL_NUMBER ? (Result.VariantPeakPowerKw / Result.BaselinePeakPowerKw - 1.0f) * 100.0f : 0.0f;
    Result.MassDeltaKg = Result.VariantMassKg - Result.BaselineMassKg;
    Result.Assumptions.Add(TEXT("Power is evaluated by multiplying the stored Engine Simulator output curve."));
    Result.Assumptions.Add(TEXT("Final drive, suspension, and tire multipliers are reported as variant settings and require a physics backend for measured results."));
    return Result;
}

bool UVehicleTelemetryService::SaveRecordingToAsset(UVehicleDataAsset* VehicleAsset, const FTelemetryRecording& Recording)
{
    if (!VehicleAsset)
    {
        return false;
    }
    TArray<FString> Warnings;
    TArray<FString> Errors;
    if (!ValidateRecording(Recording, Warnings, Errors))
    {
        return false;
    }
    VehicleAsset->Modify();
    VehicleAsset->TelemetryRecordings.Add(Recording);
    VehicleAsset->MarkPackageDirty();
    return true;
}

UVehicleTelemetryRecorderComponent::UVehicleTelemetryRecorderComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UVehicleTelemetryRecorderComponent::StartRecording()
{
    ActiveRecording = FTelemetryRecording();
    ActiveRecording.RecordingName = RecordingName;
    ActiveRecording.bIsPreviewOrDummyData = false;
    Playback = FTelemetryPlaybackState();
    SetComponentTickEnabled(false);
}

bool UVehicleTelemetryRecorderComponent::StopRecording()
{
    const bool bSaved = UVehicleTelemetryService::SaveRecordingToAsset(VehicleAsset, ActiveRecording);
    return bSaved;
}

void UVehicleTelemetryRecorderComponent::CaptureSample(const FTelemetrySample& Sample)
{
    if (ActiveRecording.RecordingName.IsNone())
    {
        return;
    }
    ActiveRecording.Samples.Add(Sample);
}

void UVehicleTelemetryRecorderComponent::BeginPlayback()
{
    TArray<FString> Warnings;
    TArray<FString> Errors;
    if (!UVehicleTelemetryService::ValidateRecording(ActiveRecording, Warnings, Errors))
    {
        Playback.bPlaying = false;
        return;
    }
    Playback.bPlaying = true;
    Playback.TimeSeconds = 0.0f;
    Playback.CurrentSample = ActiveRecording.Samples[0];
    SetComponentTickEnabled(true);
}

void UVehicleTelemetryRecorderComponent::StopPlayback()
{
    Playback.bPlaying = false;
    SetComponentTickEnabled(false);
}

void UVehicleTelemetryRecorderComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!Playback.bPlaying)
    {
        return;
    }
    Playback.TimeSeconds += FMath::Max(0.0f, DeltaTime);
    Playback.CurrentSample = UVehicleTelemetryService::SampleAtTime(ActiveRecording, Playback.TimeSeconds);
    if (ActiveRecording.Samples.Num() > 0 && Playback.TimeSeconds >= ActiveRecording.Samples.Last().TimeSeconds)
    {
        Playback.TimeSeconds = ActiveRecording.Samples.Last().TimeSeconds;
        Playback.CurrentSample = ActiveRecording.Samples.Last();
        Playback.bPlaying = false;
        SetComponentTickEnabled(false);
    }
}
