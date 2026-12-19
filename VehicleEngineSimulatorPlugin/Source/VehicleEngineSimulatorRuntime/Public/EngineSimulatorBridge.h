#pragma once

#include "CoreMinimal.h"
#include "VehicleDataTypes.h"
#include "EngineSimulatorBridge.generated.h"

USTRUCT(BlueprintType)
struct FEngineSimulatorSource
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FString ScriptFile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FString EngineNode;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Engine Simulator")
    FString ExpectedRunExpression = TEXT("run(engine: ENGINE_NODE())");
};

UCLASS(BlueprintType)
class VEHICLEENGINESIMULATORRUNTIME_API UEngineSimulatorBridge : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    bool IsConfigured() const;

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    bool GetTorqueAndPowerAtRPM(float RPM, float& OutTorqueNm, float& OutPowerKw) const;

    UFUNCTION(BlueprintCallable, Category="Engine Output")
    static FEngineOutputSummary CalculateOutputSummary(const TArray<FEngineOutputPoint>& Curve);

    UFUNCTION(BlueprintCallable, Category="Engine Output")
    static void RecalculateOutputCurve(UPARAM(ref) TArray<FEngineOutputPoint>& Curve, EEngineDataSource Source, bool bPreserveUserEditedPoints = true);

    UFUNCTION(BlueprintCallable, Category="Engine Simulator")
    FEngineSimulatorSource GetSource() const { return Source; }

    void Configure(const FEngineSimulatorSource& InSource, const TArray<FEngineOutputPoint>& InCurve);

private:
    UPROPERTY()
    FEngineSimulatorSource Source;

    UPROPERTY()
    TArray<FEngineOutputPoint> OutputCurve;
};
