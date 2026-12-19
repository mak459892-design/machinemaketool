#pragma once

#include "CoreMinimal.h"
#include "EngineSimulatorScriptAnalyzer.generated.h"

USTRUCT(BlueprintType)
struct FEngineSimulatorScriptParameter
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString NodeName;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString ParameterName;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString RawValue;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString ValueType;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString UnitName;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    int32 LineNumber = 0;
};

USTRUCT(BlueprintType)
struct FEngineSimulatorScriptNode
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString NodeType;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString NodeName;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    int32 LineNumber = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FEngineSimulatorScriptParameter> Parameters;
};

USTRUCT(BlueprintType)
struct FEngineSimulatorScriptAnalysis
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    bool bSyntaxValid = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    FString SourceHash;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    int32 LineCount = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FEngineSimulatorScriptNode> Nodes;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FEngineSimulatorScriptParameter> Parameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FString> UnsupportedParameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FString> Warnings;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Engine Simulator Analysis")
    TArray<FString> Errors;
};

UCLASS()
class VEHICLEENGINESIMULATORRUNTIME_API UEngineSimulatorScriptAnalyzer : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static FEngineSimulatorScriptAnalysis AnalyzeScriptText(const FString& SourceText);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    static bool HasParameter(const FEngineSimulatorScriptAnalysis& Analysis, const FString& NodeName, const FString& ParameterName);
};
