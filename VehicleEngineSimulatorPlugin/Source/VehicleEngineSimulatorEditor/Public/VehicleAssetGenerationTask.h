#pragma once

#include "CoreMinimal.h"
#include "HAL/ThreadSafeBool.h"
#include "VehicleAssetGenerationService.h"
#include "VehicleAssetGenerationTask.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FVehicleAssetGenerationProgress, float);
DECLARE_MULTICAST_DELEGATE_OneParam(FVehicleAssetGenerationCompleted, const FVehicleAssetGenerationResult&);

UCLASS()
class VEHICLEENGINESIMULATOREDITOR_API UVehicleAssetGenerationTask : public UObject
{
    GENERATED_BODY()

public:
    void Start(const FVehicleAssetGenerationOptions& Options, float TimeoutSeconds = 600.0f);
    void Cancel();
    bool IsRunning() const { return bRunning; }
    const FVehicleAssetGenerationResult& GetResult() const { return Result; }

    FVehicleAssetGenerationProgress& OnProgress() { return ProgressDelegate; }
    FVehicleAssetGenerationCompleted& OnCompleted() { return CompletedDelegate; }

private:
    void CompleteOnGameThread(const FVehicleAssetGenerationResult& CompletedResult);

    TSharedPtr<class FThreadSafeBool> CancelRequested;
    FThreadSafeBool bRunning = false;
    FVehicleAssetGenerationResult Result;
    FVehicleAssetGenerationProgress ProgressDelegate;
    FVehicleAssetGenerationCompleted CompletedDelegate;
};
