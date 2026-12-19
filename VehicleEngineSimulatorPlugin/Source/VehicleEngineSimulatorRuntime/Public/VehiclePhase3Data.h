#pragma once

#include "CoreMinimal.h"
#include "VehiclePhase3Data.generated.h"

UENUM(BlueprintType)
enum class EOrthographicView : uint8
{
    Front,
    Side,
    Top
};

USTRUCT(BlueprintType)
struct FOrthographicReference
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference")
    EOrthographicView View = EOrthographicView::Side;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference")
    TObjectPtr<UTexture2D> Image = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Opacity = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference", meta=(ClampMin="0.0"))
    float ReferenceLengthMm = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference")
    FVector2D Offset = FVector2D::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Reference")
    float RotationDegrees = 0.0f;
};

USTRUCT(BlueprintType)
struct FSuspensionGeometryDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FName CornerId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FVector UpperMount = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FVector LowerMount = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FVector WheelCarrier = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FVector TieRodOuter = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    FVector TieRodInner = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    float TravelMinM = -0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suspension Geometry")
    float TravelMaxM = 0.1f;
};

USTRUCT(BlueprintType)
struct FMaterialSlotData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Material")
    FName SlotName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Material")
    TObjectPtr<UMaterialInterface> Material = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Material")
    FLinearColor BaseColor = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Material", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Metallic = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Material", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Roughness = 0.5f;
};

USTRUCT(BlueprintType)
struct FLiveryLayerData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Livery")
    FName LayerName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Livery")
    TObjectPtr<UTexture2D> Texture = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Livery")
    FLinearColor Tint = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Livery", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Opacity = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Livery")
    bool bMirrorAcrossCenterline = false;
};

USTRUCT(BlueprintType)
struct FAnimationTrackData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    FName TrackName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    FName TargetPartId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    FVector Pivot = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    FVector Axis = FVector::UpVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    TArray<float> KeyTimes;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
    TArray<FTransform> KeyTransforms;
};

USTRUCT(BlueprintType)
struct FSoundChannelData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    FName ChannelName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    FString SourceAssetPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    FVector LocalPosition = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    float Volume = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    float Pitch = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound")
    bool bEngineSimulatorSource = false;
};

UENUM(BlueprintType)
enum class EDashboardElementType : uint8
{
    Text,
    Gauge,
    Needle,
    WarningLight,
    Image
};

USTRUCT(BlueprintType)
struct FDashboardElementData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    FName ElementId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    EDashboardElementType Type = EDashboardElementType::Text;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    FName TelemetryChannel = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    FVector2D Position = FVector2D::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    FVector2D Size = FVector2D(100.0f, 100.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dashboard")
    FLinearColor Color = FLinearColor::White;
};

USTRUCT(BlueprintType)
struct FKn5CapabilityReport
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    bool bHeaderRecognized = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    int32 DetectedVersion = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    bool bMeshConversionSupported = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    bool bMaterialConversionSupported = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5")
    TArray<FString> UnsupportedSections;
};
