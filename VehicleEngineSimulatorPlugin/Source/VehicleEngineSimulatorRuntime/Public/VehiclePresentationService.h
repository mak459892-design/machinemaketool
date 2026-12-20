#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "VehiclePhase3Data.h"
#include "VehiclePresentationService.generated.h"

USTRUCT(BlueprintType)
struct FVehicleSoundRuntimeValue
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    FName ChannelName = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    FString EffectiveSourceAssetPath;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    float Volume = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    float Pitch = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    bool bUsesEngineSimulator = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound")
    float TurboAmplitude = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehicleDashboardRuntimeValue
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dashboard")
    FName ElementId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dashboard")
    float Value = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dashboard")
    bool bWarning = false;
};

USTRUCT(BlueprintType)
struct FVehicleLiveryPlan
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Livery")
    int32 LayerCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Livery")
    int32 MirroredLayerCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Livery")
    TArray<FString> Warnings;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UVehiclePresentationService : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Vehicle Presentation")
    static bool NormalizePresentationData(UVehicleDataAsset* VehicleAsset, TArray<FString>& OutWarnings, TArray<FString>& OutErrors);

    UFUNCTION(BlueprintCallable, Category="Vehicle Presentation")
    static FVehicleLiveryPlan BuildLiveryPlan(const UVehicleDataAsset* VehicleAsset);

    UFUNCTION(BlueprintCallable, Category="Vehicle Presentation")
    static TArray<FVehicleSoundRuntimeValue> EvaluateSoundChannels(const UVehicleDataAsset* VehicleAsset, float EngineRpm, float Throttle, float Load);

    UFUNCTION(BlueprintCallable, Category="Vehicle Presentation")
    static TArray<FVehicleSoundRuntimeValue> EvaluateEngineSimulatorSoundChannels(const UVehicleDataAsset* VehicleAsset, const FKsRacingEngineAudioInput& AudioInput);

    UFUNCTION(BlueprintPure, Category="Vehicle Presentation")
    static FTransform SampleAnimationTrack(const FAnimationTrackData& Track, float TimeSeconds);

    UFUNCTION(BlueprintCallable, Category="Vehicle Presentation")
    static TArray<FVehicleDashboardRuntimeValue> EvaluateDashboard(const UVehicleDataAsset* VehicleAsset, const TMap<FName, float>& ChannelValues);
};
