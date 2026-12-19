#include "VehicleAssetGenerationTask.h"

#include "Async/Async.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"

namespace
{
    FString QuoteArgument(const FString& Value)
    {
        FString Escaped = Value;
        Escaped.ReplaceInline(TEXT("\\"), TEXT("/"));
        Escaped.ReplaceInline(TEXT("\""), TEXT("\\\""));
        return FString::Printf(TEXT("\"%s\""), *Escaped);
    }
}

void UVehicleAssetGenerationTask::Start(const FVehicleAssetGenerationOptions& Options, float TimeoutSeconds)
{
    if (bRunning || Options.InputFolder.IsEmpty())
    {
        return;
    }

    const FVehicleAssetGenerationResult Plan = UVehicleAssetGenerationService::BuildGenerationPlan(Options);
    if (!Plan.bCanRun)
    {
        Result = Plan;
        CompleteOnGameThread(Result);
        return;
    }

    AddToRoot();
    bRunning = true;
    Result = FVehicleAssetGenerationResult();
    CancelRequested = MakeShared<FThreadSafeCounter>(0);
    const TWeakObjectPtr<UVehicleAssetGenerationTask> WeakThis(this);
    const TSharedPtr<FThreadSafeCounter> LocalCancel = CancelRequested;
    const float SafeTimeout = FMath::Max(1.0f, TimeoutSeconds);

    Async(EAsyncExecution::ThreadPool, [WeakThis, LocalCancel, Options, SafeTimeout]()
    {
        FVehicleAssetGenerationResult LocalResult = UVehicleAssetGenerationService::BuildGenerationPlan(Options);
        if (!LocalResult.bCanRun)
        {
            AsyncTask(ENamedThreads::GameThread, [WeakThis, LocalResult]()
            {
                if (UVehicleAssetGenerationTask* Task = WeakThis.Get())
                {
                    Task->CompleteOnGameThread(LocalResult);
                }
            });
            return;
        }

        const FString Script = FPaths::ConvertRelativePathToFull(FPaths::Combine(Options.ConverterSettings.ConverterRoot, TEXT("kn5conv.py")));
        const FString Input = FPaths::ConvertRelativePathToFull(Options.InputFolder);
        const FString Output = FPaths::ConvertRelativePathToFull(Options.ConverterSettings.OutputDirectory);
        FString Arguments = FString::Printf(TEXT("%s %s %s"), *QuoteArgument(Script), *QuoteArgument(Input), *QuoteArgument(Output));
        if (Options.ConverterSettings.bIncludeInactive) Arguments += TEXT(" --include-inactive");
        if (Options.ConverterSettings.bVerbose) Arguments += TEXT(" -v");

        void* ReadPipe = nullptr;
        void* WritePipe = nullptr;
        FPlatformProcess::CreatePipe(ReadPipe, WritePipe);
        uint32 ProcessId = 0;
        FProcHandle Process = FPlatformProcess::CreateProc(
            *Options.ConverterSettings.PythonExecutable,
            *Arguments,
            true,
            false,
            false,
            &ProcessId,
            0,
            nullptr,
            WritePipe,
            nullptr);
        LocalResult.bProcessStarted = Process.IsValid();
        if (!LocalResult.bProcessStarted)
        {
            LocalResult.Errors.Add(TEXT("Could not start the KN5 converter process."));
            FPlatformProcess::ClosePipe(ReadPipe, WritePipe);
            AsyncTask(ENamedThreads::GameThread, [WeakThis, LocalResult]()
            {
                if (UVehicleAssetGenerationTask* Task = WeakThis.Get()) Task->CompleteOnGameThread(LocalResult);
            });
            return;
        }

        const double StartTime = FPlatformTime::Seconds();
        FString CapturedOutput;
        while (FPlatformProcess::IsProcRunning(Process))
        {
            const double Elapsed = FPlatformTime::Seconds() - StartTime;
            const float Progress = FMath::Clamp(static_cast<float>(Elapsed / SafeTimeout), 0.0f, 0.95f);
            if (UVehicleAssetGenerationTask* Task = WeakThis.Get())
            {
                AsyncTask(ENamedThreads::GameThread, [WeakThis, Progress]()
                {
                    if (UVehicleAssetGenerationTask* InnerTask = WeakThis.Get()) InnerTask->ProgressDelegate.Broadcast(Progress);
                });
            }

            const FString Chunk = FPlatformProcess::ReadPipe(ReadPipe);
            if (!Chunk.IsEmpty()) CapturedOutput += Chunk;
            if (LocalCancel->GetValue() != 0)
            {
                FPlatformProcess::TerminateProc(Process, true);
                LocalResult.Warnings.Add(TEXT("KN5 conversion was cancelled by the user."));
                break;
            }
            if (Elapsed >= SafeTimeout)
            {
                FPlatformProcess::TerminateProc(Process, true);
                LocalResult.Errors.Add(FString::Printf(TEXT("KN5 conversion timed out after %.1f seconds."), SafeTimeout));
                break;
            }
            FPlatformProcess::Sleep(0.05f);
        }

        const FString FinalOutput = FPlatformProcess::ReadPipe(ReadPipe);
        if (!FinalOutput.IsEmpty()) CapturedOutput += FinalOutput;
        if (!CapturedOutput.IsEmpty()) LocalResult.GeneratedFeatureReport.Add(CapturedOutput);
        FPlatformProcess::GetProcReturnCode(Process, &LocalResult.ReturnCode);
        if (LocalResult.Errors.IsEmpty() && LocalResult.ReturnCode != 0)
        {
            LocalResult.Errors.Add(FString::Printf(TEXT("KN5 converter exited with code %d."), LocalResult.ReturnCode));
        }
        if (LocalResult.Errors.IsEmpty() && LocalCancel->GetValue() == 0)
        {
            LocalResult.bExternalConversionCompleted = true;
            LocalResult.bUnrealAssetsGenerated = false;
            LocalResult.bRequiresUnrealEditorImport = true;
            LocalResult.Warnings.Add(TEXT("External conversion completed. Unreal Assets still require an Unreal Editor import adapter."));
        }
        FPlatformProcess::CloseProc(Process);
        FPlatformProcess::ClosePipe(ReadPipe, WritePipe);

        AsyncTask(ENamedThreads::GameThread, [WeakThis, LocalResult]()
        {
            if (UVehicleAssetGenerationTask* Task = WeakThis.Get()) Task->CompleteOnGameThread(LocalResult);
        });
    });
}

void UVehicleAssetGenerationTask::Cancel()
{
    if (CancelRequested.IsValid())
    {
        CancelRequested->Set(1);
    }
}

void UVehicleAssetGenerationTask::CompleteOnGameThread(const FVehicleAssetGenerationResult& CompletedResult)
{
    Result = CompletedResult;
    bRunning = false;
    ProgressDelegate.Broadcast(1.0f);
    CompletedDelegate.Broadcast(Result);
    RemoveFromRoot();
}
