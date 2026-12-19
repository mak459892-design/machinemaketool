#pragma once

#include "CoreMinimal.h"
#include "Kn5ConverterBridge.generated.h"

USTRUCT(BlueprintType)
struct FKn5ConverterSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    FString PythonExecutable = TEXT("python");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    FString ConverterRoot;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    FString UnrealImportScript;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    FString OutputDirectory;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    bool bIncludeInactive = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="KN5 Converter")
    bool bVerbose = false;
};

USTRUCT(BlueprintType)
struct FKn5ConverterValidation
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5 Converter")
    bool bValid = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5 Converter")
    TArray<FString> Errors;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="KN5 Converter")
    TArray<FString> Warnings;
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UKn5ConverterBridge : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="KN5 Converter")
    static FKn5ConverterValidation ValidateSettings(const FKn5ConverterSettings& Settings);

    UFUNCTION(BlueprintCallable, Category="KN5 Converter")
    static FString BuildTrackConvertCommand(const FKn5ConverterSettings& Settings, const FString& InputTrackFolder);

    UFUNCTION(BlueprintCallable, Category="KN5 Converter")
    static FString BuildUnrealImportCommand(const FKn5ConverterSettings& Settings, const FString& ManifestPath);
};
