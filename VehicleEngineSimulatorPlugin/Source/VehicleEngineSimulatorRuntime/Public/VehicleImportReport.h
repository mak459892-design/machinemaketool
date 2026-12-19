#pragma once

#include "CoreMinimal.h"
#include "VehicleImportReport.generated.h"

UENUM(BlueprintType)
enum class EVehicleSourceFormat : uint8
{
    FBX,
    OBJ,
    glTF,
    GLB,
    KN5,
    Unknown
};

USTRUCT(BlueprintType)
struct FVehicleImportReport
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    EVehicleSourceFormat DetectedFormat = EVehicleSourceFormat::Unknown;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bHeaderRecognized = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    bool bConversionSupported = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> ConvertedData;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Import")
    TArray<FString> Errors;
};
