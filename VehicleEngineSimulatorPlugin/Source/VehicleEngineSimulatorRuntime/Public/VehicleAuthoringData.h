#pragma once

#include "CoreMinimal.h"
#include "VehicleAuthoringData.generated.h"

UENUM(BlueprintType)
enum class EVehicleDriveType : uint8
{
    FF,
    FR,
    MR,
    RR,
    AWD,
    FourWD
};

UENUM(BlueprintType)
enum class ETransmissionType : uint8
{
    Manual,
    Automatic,
    DCT,
    CVT
};

USTRUCT(BlueprintType)
struct FTransmissionData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission")
    ETransmissionType Type = ETransmissionType::Manual;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission", meta=(ClampMin="1"))
    int32 ForwardGearCount = 5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission")
    TArray<float> GearRatios;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission", meta=(ClampMin="0.0"))
    float FinalDriveRatio = 3.9f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission", meta=(ClampMin="0.0"))
    float ReverseRatio = -3.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Transmission", meta=(ClampMin="0.0"))
    float ShiftTimeSeconds = 0.2f;
};

USTRUCT(BlueprintType)
struct FDifferentialData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Differential")
    bool bLimitedSlip = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Differential", meta=(ClampMin="0.0", ClampMax="1.0"))
    float AccelLockRatio = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Differential", meta=(ClampMin="0.0", ClampMax="1.0"))
    float DecelLockRatio = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Differential", meta=(ClampMin="0.0"))
    float PreloadNm = 0.0f;
};

USTRUCT(BlueprintType)
struct FSuspensionCornerData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension", meta=(ClampMin="0.0"))
    float SpringRateNPerM = 30000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension", meta=(ClampMin="0.0"))
    float CompressionDampingNsPerM = 2500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension", meta=(ClampMin="0.0"))
    float ReboundDampingNsPerM = 3500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension")
    float StaticCamberDegrees = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension")
    float StaticToeDegrees = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension", meta=(ClampMin="0.0"))
    float TravelMeters = 0.15f;
};

USTRUCT(BlueprintType)
struct FTireData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float WidthMm = 225.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float AspectRatio = 45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float RimDiameterInches = 17.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float MassKg = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float LongitudinalGrip = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tire", meta=(ClampMin="0.0"))
    float LateralGrip = 1.0f;
};

USTRUCT(BlueprintType)
struct FBrakeData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Brake", meta=(ClampMin="0.0"))
    float DiscDiameterMm = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Brake", meta=(ClampMin="0.0"))
    float PadFrictionCoefficient = 0.4f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Brake", meta=(ClampMin="0.0"))
    float MaxBrakeTorqueNm = 2500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Brake", meta=(ClampMin="0.0", ClampMax="1.0"))
    float FrontBrakeBias = 0.65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Brake")
    bool bABS = true;
};

USTRUCT(BlueprintType)
struct FAerodynamicsData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aerodynamics")
    float LiftCoefficient = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aerodynamics")
    float DragCoefficient = 0.32f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aerodynamics", meta=(ClampMin="0.0"))
    float FrontalAreaM2 = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aerodynamics")
    float CenterOfPressureX = 0.0f;
};

USTRUCT(BlueprintType)
struct FVehiclePartData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    FName PartId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    FName ParentPartId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    FName Category = TEXT("Other");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    TObjectPtr<UObject> Asset = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part", meta=(ClampMin="0.0"))
    float MassKg = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    FVector LocalCenterOfMass = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    FTransform LocalTransform = FTransform::Identity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part")
    bool bVisible = true;
};

USTRUCT(BlueprintType)
struct FVehicleImportRecord
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    FString SourceFile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    FString Format;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    bool bConversionSucceeded = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Import")
    TArray<FString> Warnings;
};

USTRUCT(BlueprintType)
struct FTelemetryChannel
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FName ChannelName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    FString Unit;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Telemetry")
    TArray<float> Samples;
};
