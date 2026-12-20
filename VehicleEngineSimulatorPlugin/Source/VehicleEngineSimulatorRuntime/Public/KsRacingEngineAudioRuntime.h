#pragma once

#include "CoreMinimal.h"
#include "KsRacingEngineAudioRuntime.generated.h"

UENUM(BlueprintType)
enum class EKsRacingAudioDataSource : uint8
{
    Unknown,
    EngineSimulatorParsed,
    UserEdited,
    Estimated
};

USTRUCT(BlueprintType)
struct FKsRacingEngineAudioData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    int32 DataVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    int32 CylinderCount = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    TArray<int32> FiringOrder;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float ExhaustPrimaryLengthMeters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float ExhaustPrimaryDiameterMeters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float IntakeLengthMeters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float IntakeDiameterMeters = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float TurboInertia = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float TurboMaximumBoostKpa = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    bool bHasTurbocharger = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    EKsRacingAudioDataSource Source = EKsRacingAudioDataSource::Unknown;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(MultiLine=true))
    TArray<FString> Warnings;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    FString OriginalScript;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    TArray<FString> EngineSimulatorImpulseResponseFiles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    TArray<FString> ImportedSoundWaveAssetPaths;
};

USTRUCT(BlueprintType)
struct FKsRacingEngineAudioInput
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    float EngineRpm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Throttle = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0", ClampMax="1.0"))
    float EngineLoad = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float TurboRpm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio", meta=(ClampMin="0.0"))
    float BoostKpa = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KsRacing Audio")
    bool bThrottleClosed = false;
};

USTRUCT(BlueprintType)
struct FKsRacingEngineAudioOutput
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float CombustionPulseRateHz = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float ExhaustPulseAmplitude = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float IntakeAmplitude = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float TurboWhineAmplitude = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float BlowOffAmplitude = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KsRacing Audio")
    float FundamentalFrequencyHz = 0.0f;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UKsRacingEngineAudioRuntime : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category="KsRacing Audio")
    static FKsRacingEngineAudioOutput Evaluate(const FKsRacingEngineAudioData& Data, const FKsRacingEngineAudioInput& Input);

    UFUNCTION(BlueprintPure, Category="KsRacing Audio")
    static bool Validate(const FKsRacingEngineAudioData& Data, TArray<FString>& OutWarnings);
};
