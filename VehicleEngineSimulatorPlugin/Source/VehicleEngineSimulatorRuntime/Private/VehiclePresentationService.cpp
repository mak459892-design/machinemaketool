#include "VehiclePresentationService.h"

bool UVehiclePresentationService::NormalizePresentationData(UVehicleDataAsset* VehicleAsset, TArray<FString>& OutWarnings, TArray<FString>& OutErrors)
{
    OutWarnings.Reset();
    OutErrors.Reset();
    if (!VehicleAsset)
    {
        OutErrors.Add(TEXT("Vehicle asset is null."));
        return false;
    }

    for (FMaterialSlotData& Material : VehicleAsset->MaterialSlots)
    {
        Material.Metallic = FMath::Clamp(Material.Metallic, 0.0f, 1.0f);
        Material.Roughness = FMath::Clamp(Material.Roughness, 0.0f, 1.0f);
        if (Material.SlotName.IsNone())
        {
            OutWarnings.Add(TEXT("Material slot has no name."));
        }
    }
    for (FLiveryLayerData& Layer : VehicleAsset->LiveryLayers)
    {
        Layer.Opacity = FMath::Clamp(Layer.Opacity, 0.0f, 1.0f);
        if (Layer.LayerName.IsNone())
        {
            OutWarnings.Add(TEXT("Livery layer has no name."));
        }
        if (!Layer.Texture)
        {
            OutWarnings.Add(FString::Printf(TEXT("Livery layer %s has no texture."), *Layer.LayerName.ToString()));
        }
    }
    for (const FAnimationTrackData& Track : VehicleAsset->AnimationTracks)
    {
        if (Track.KeyTimes.Num() != Track.KeyTransforms.Num())
        {
            OutErrors.Add(FString::Printf(TEXT("Animation track %s has mismatched key time and transform counts."), *Track.TrackName.ToString()));
        }
        if (Track.KeyTimes.Num() > 1)
        {
            for (int32 Index = 1; Index < Track.KeyTimes.Num(); ++Index)
            {
                if (Track.KeyTimes[Index] < Track.KeyTimes[Index - 1])
                {
                    OutErrors.Add(FString::Printf(TEXT("Animation track %s key times are not sorted."), *Track.TrackName.ToString()));
                    break;
                }
            }
        }
    }
    for (const FSoundChannelData& Sound : VehicleAsset->SoundChannels)
    {
        if (Sound.bEngineSimulatorSource && !VehicleAsset->bUseEngineSimulatorAudio)
        {
            OutWarnings.Add(FString::Printf(TEXT("Sound channel %s requests Engine Simulator but the vehicle audio flag is disabled."), *Sound.ChannelName.ToString()));
        }
        if (Sound.bEngineSimulatorSource && VehicleAsset->EngineSimulatorScriptFile.IsEmpty())
        {
            OutWarnings.Add(FString::Printf(TEXT("Sound channel %s requests Engine Simulator but no script is configured."), *Sound.ChannelName.ToString()));
        }
    }
    VehicleAsset->Modify();
    VehicleAsset->MarkPackageDirty();
    return OutErrors.Num() == 0;
}

FVehicleLiveryPlan UVehiclePresentationService::BuildLiveryPlan(const UVehicleDataAsset* VehicleAsset)
{
    FVehicleLiveryPlan Plan;
    if (!VehicleAsset)
    {
        Plan.Warnings.Add(TEXT("Vehicle asset is null."));
        return Plan;
    }
    Plan.LayerCount = VehicleAsset->LiveryLayers.Num();
    for (const FLiveryLayerData& Layer : VehicleAsset->LiveryLayers)
    {
        if (Layer.bMirrorAcrossCenterline)
        {
            ++Plan.MirroredLayerCount;
        }
        if (!Layer.Texture)
        {
            Plan.Warnings.Add(FString::Printf(TEXT("Layer %s has no texture and will be skipped by the material application step."), *Layer.LayerName.ToString()));
        }
    }
    return Plan;
}

TArray<FVehicleSoundRuntimeValue> UVehiclePresentationService::EvaluateSoundChannels(const UVehicleDataAsset* VehicleAsset, float EngineRpm, float Throttle, float Load)
{
    TArray<FVehicleSoundRuntimeValue> Results;
    if (!VehicleAsset)
    {
        return Results;
    }
    const float NormalizedRpm = FMath::Clamp(EngineRpm / 8000.0f, 0.0f, 1.0f);
    const float NormalizedThrottle = FMath::Clamp(Throttle, 0.0f, 1.0f);
    const float NormalizedLoad = FMath::Clamp(Load, 0.0f, 1.0f);
    for (const FSoundChannelData& Channel : VehicleAsset->SoundChannels)
    {
        FVehicleSoundRuntimeValue Value;
        Value.ChannelName = Channel.ChannelName;
        Value.Volume = FMath::Max(0.0f, Channel.Volume) * (0.35f + 0.65f * FMath::Max(NormalizedThrottle, NormalizedLoad));
        Value.Pitch = FMath::Max(0.01f, Channel.Pitch) * (0.85f + 0.30f * NormalizedRpm);
        Value.bUsesEngineSimulator = Channel.bEngineSimulatorSource && VehicleAsset->bUseEngineSimulatorAudio;
        Value.EffectiveSourceAssetPath = Value.bUsesEngineSimulator
            ? (VehicleAsset->KsRacingEngineAudio.ImportedSoundWaveAssetPaths.Num() > 0 ? VehicleAsset->KsRacingEngineAudio.ImportedSoundWaveAssetPaths[0] : VehicleAsset->EngineSimulatorScriptFile)
            : Channel.SourceAssetPath;
        Results.Add(Value);
    }
    return Results;
}

TArray<FVehicleSoundRuntimeValue> UVehiclePresentationService::EvaluateEngineSimulatorSoundChannels(const UVehicleDataAsset* VehicleAsset, const FKsRacingEngineAudioInput& AudioInput)
{
    TArray<FVehicleSoundRuntimeValue> Results;
    if (!VehicleAsset) return Results;

    const FKsRacingEngineAudioOutput AudioOutput = UKsRacingEngineAudioRuntime::Evaluate(VehicleAsset->KsRacingEngineAudio, AudioInput);
    const float NormalizedRpm = FMath::Clamp(AudioInput.EngineRpm / 8000.0f, 0.0f, 1.0f);
    const float EngineActivity = FMath::Clamp(FMath::Max(AudioOutput.ExhaustPulseAmplitude, AudioOutput.IntakeAmplitude), 0.0f, 1.0f);
    const float TurboActivity = FMath::Clamp(AudioOutput.TurboWhineAmplitude, 0.0f, 1.0f);
    for (const FSoundChannelData& Channel : VehicleAsset->SoundChannels)
    {
        FVehicleSoundRuntimeValue Value;
        Value.ChannelName = Channel.ChannelName;
        Value.bUsesEngineSimulator = Channel.bEngineSimulatorSource && VehicleAsset->bUseEngineSimulatorAudio;
        Value.EffectiveSourceAssetPath = Value.bUsesEngineSimulator
            ? (VehicleAsset->KsRacingEngineAudio.ImportedSoundWaveAssetPaths.Num() > 0 ? VehicleAsset->KsRacingEngineAudio.ImportedSoundWaveAssetPaths[0] : VehicleAsset->EngineSimulatorScriptFile)
            : Channel.SourceAssetPath;
        const float StateVolume = Value.bUsesEngineSimulator ? (0.20f + 0.80f * EngineActivity) : 1.0f;
        Value.Volume = FMath::Max(0.0f, Channel.Volume) * StateVolume;
        Value.Pitch = FMath::Max(0.01f, Channel.Pitch) * (0.75f + 0.50f * NormalizedRpm);
        Value.TurboAmplitude = Value.bUsesEngineSimulator ? TurboActivity : 0.0f;
        Results.Add(Value);
    }
    return Results;
}

FTransform UVehiclePresentationService::SampleAnimationTrack(const FAnimationTrackData& Track, float TimeSeconds)
{
    const int32 Count = FMath::Min(Track.KeyTimes.Num(), Track.KeyTransforms.Num());
    if (Count == 0)
    {
        return FTransform::Identity;
    }
    if (Count == 1 || TimeSeconds <= Track.KeyTimes[0])
    {
        return Track.KeyTransforms[0];
    }
    for (int32 Index = 1; Index < Count; ++Index)
    {
        if (TimeSeconds <= Track.KeyTimes[Index])
        {
            const float Range = Track.KeyTimes[Index] - Track.KeyTimes[Index - 1];
            const float Alpha = Range > KINDA_SMALL_NUMBER ? (TimeSeconds - Track.KeyTimes[Index - 1]) / Range : 0.0f;
            FTransform Result;
            Result.Blend(Track.KeyTransforms[Index - 1], Track.KeyTransforms[Index], FMath::Clamp(Alpha, 0.0f, 1.0f));
            return Result;
        }
    }
    return Track.KeyTransforms[Count - 1];
}

TArray<FVehicleDashboardRuntimeValue> UVehiclePresentationService::EvaluateDashboard(const UVehicleDataAsset* VehicleAsset, const TMap<FName, float>& ChannelValues)
{
    TArray<FVehicleDashboardRuntimeValue> Results;
    if (!VehicleAsset)
    {
        return Results;
    }
    for (const FDashboardElementData& Element : VehicleAsset->DashboardElements)
    {
        FVehicleDashboardRuntimeValue Value;
        Value.ElementId = Element.ElementId;
        Value.Value = ChannelValues.FindRef(Element.TelemetryChannel);
        Value.bWarning = Element.Type == EDashboardElementType::WarningLight && Value.Value > 0.5f;
        Results.Add(Value);
    }
    return Results;
}
