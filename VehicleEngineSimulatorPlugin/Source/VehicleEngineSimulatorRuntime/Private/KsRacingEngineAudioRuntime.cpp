#include "KsRacingEngineAudioRuntime.h"

FKsRacingEngineAudioOutput UKsRacingEngineAudioRuntime::Evaluate(const FKsRacingEngineAudioData& Data, const FKsRacingEngineAudioInput& Input)
{
    FKsRacingEngineAudioOutput Output;
    const float Rpm = FMath::Max(0.0f, Input.EngineRpm);
    const float Throttle = FMath::Clamp(Input.Throttle, 0.0f, 1.0f);
    const float Load = FMath::Clamp(Input.EngineLoad, 0.0f, 1.0f);
    const int32 Cylinders = FMath::Max(1, Data.CylinderCount);

    // Four-stroke engines fire once per cylinder every two crank revolutions.
    Output.CombustionPulseRateHz = Rpm / 120.0f * static_cast<float>(Cylinders);
    Output.FundamentalFrequencyHz = Output.CombustionPulseRateHz;
    Output.ExhaustPulseAmplitude = FMath::Clamp(0.15f + 0.85f * FMath::Max(Throttle, Load), 0.0f, 1.0f);
    Output.IntakeAmplitude = FMath::Clamp(0.10f + 0.90f * Throttle * (0.35f + 0.65f * Load), 0.0f, 1.0f);

    if (Data.bHasTurbocharger)
    {
        const float TurboFactor = FMath::Clamp(Input.TurboRpm / 100000.0f, 0.0f, 1.0f);
        const float BoostFactor = Data.TurboMaximumBoostKpa > KINDA_SMALL_NUMBER
            ? FMath::Clamp(Input.BoostKpa / Data.TurboMaximumBoostKpa, 0.0f, 1.0f)
            : 0.0f;
        Output.TurboWhineAmplitude = FMath::Clamp(0.65f * TurboFactor + 0.35f * BoostFactor, 0.0f, 1.0f);
        if (Input.bThrottleClosed && (Input.BoostKpa > 0.0f || Input.TurboRpm > 0.0f))
        {
            Output.BlowOffAmplitude = FMath::Clamp(0.5f * BoostFactor + 0.5f * TurboFactor, 0.0f, 1.0f);
        }
    }
    return Output;
}

bool UKsRacingEngineAudioRuntime::Validate(const FKsRacingEngineAudioData& Data, TArray<FString>& OutWarnings)
{
    OutWarnings.Reset();
    bool bValid = true;
    if (Data.DataVersion <= 0)
    {
        OutWarnings.Add(TEXT("KsRacing audio data version must be positive."));
        bValid = false;
    }
    if (Data.CylinderCount <= 0)
    {
        OutWarnings.Add(TEXT("Cylinder count is missing or invalid."));
        bValid = false;
    }
    if (Data.FiringOrder.Num() > 0 && Data.FiringOrder.Num() != Data.CylinderCount)
    {
        OutWarnings.Add(TEXT("Firing order length does not match cylinder count; ignition-order variation cannot be trusted."));
        bValid = false;
    }
    if (Data.bHasTurbocharger && Data.TurboMaximumBoostKpa <= 0.0f)
    {
        OutWarnings.Add(TEXT("Turbocharger is enabled but maximum boost is not available; turbo audio is incomplete."));
    }
    if (Data.ExhaustPrimaryLengthMeters <= 0.0f || Data.ExhaustPrimaryDiameterMeters <= 0.0f)
    {
        OutWarnings.Add(TEXT("Exhaust geometry is unavailable; exhaust resonance is not represented."));
    }
    if (Data.IntakeLengthMeters <= 0.0f || Data.IntakeDiameterMeters <= 0.0f)
    {
        OutWarnings.Add(TEXT("Intake geometry is unavailable; intake resonance is not represented."));
    }
    if (Data.Source == EKsRacingAudioDataSource::Unknown)
    {
        OutWarnings.Add(TEXT("Audio data source is unknown; it must not be reported as Engine Simulator-derived."));
    }
    return bValid;
}
