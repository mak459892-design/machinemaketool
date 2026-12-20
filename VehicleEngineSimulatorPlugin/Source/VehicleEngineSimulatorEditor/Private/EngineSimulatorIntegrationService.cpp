#include "EngineSimulatorIntegrationService.h"
#include "EngineSimulatorBridge.h"

#include "AssetToolsModule.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "IAssetTools.h"
#include "Sound/SoundWave.h"
#include "Misc/DateTime.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Interfaces/IPluginManager.h"

namespace
{
    FProcHandle GEngineSimulatorProcess;
    FString GStageRoot;
    FString GReviewDirectory;
    FString GLoadedScript;
    FString GLastError;

    FString GetBundledRuntimeRoot()
    {
        const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("VehicleEngineSimulator"));
        return Plugin.IsValid() ? FPaths::Combine(Plugin->GetBaseDir(), TEXT("ThirdParty"), TEXT("EngineSimulatorRuntime")) : FString();
    }

    bool ReplaceLabelValue(FString& Source, const FString& Label, const FString& Value, const FString& Unit)
    {
        const FString Prefix = FString::Printf(TEXT("label %s("), *Label);
        const int32 Start = Source.Find(Prefix, ESearchCase::IgnoreCase, ESearchDir::FromStart);
        if (Start == INDEX_NONE) return false;
        const int32 ValueStart = Start + Prefix.Len();
        const FString Suffix = FString::Printf(TEXT(" * units.%s)"), *Unit);
        const int32 ValueEnd = Source.Find(Suffix, ESearchCase::IgnoreCase, ESearchDir::FromStart, ValueStart);
        if (ValueEnd == INDEX_NONE) return false;
        Source.RemoveAt(ValueStart, ValueEnd - ValueStart);
        Source.InsertAt(ValueStart, Value);
        return true;
    }

    bool TryReadLengthParameter(const FEngineSimulatorScriptAnalysis& Analysis, const TArray<FString>& Names, float& OutMeters)
    {
        for (const FEngineSimulatorScriptParameter& Parameter : Analysis.Parameters)
        {
            bool bNameMatches = false;
            for (const FString& Name : Names)
            {
                if (Parameter.ParameterName.Equals(Name, ESearchCase::IgnoreCase))
                {
                    bNameMatches = true;
                    break;
                }
            }
            if (!bNameMatches) continue;

            FString NumericPart = Parameter.RawValue;
            const int32 ExpressionMarker = NumericPart.Find(TEXT("*"));
            if (ExpressionMarker != INDEX_NONE) NumericPart.LeftInline(ExpressionMarker);
            NumericPart.TrimStartAndEndInline();
            float Value = 0.0f;
            if (!FDefaultValueHelper::ParseFloat(*NumericPart, Value)) return false;

            if (Parameter.UnitName.Equals(TEXT("mm"), ESearchCase::IgnoreCase)) Value *= 0.001f;
            else if (Parameter.UnitName.Equals(TEXT("cm"), ESearchCase::IgnoreCase)) Value *= 0.01f;
            else if (Parameter.UnitName.Equals(TEXT("in"), ESearchCase::IgnoreCase)) Value *= 0.0254f;
            else if (!Parameter.UnitName.IsEmpty() && !Parameter.UnitName.Equals(TEXT("m"), ESearchCase::IgnoreCase)) return false;

            OutMeters = FMath::Max(0.0f, Value);
            return true;
        }
        return false;
    }

    bool TryReadScalarParameter(const FEngineSimulatorScriptAnalysis& Analysis, const TArray<FString>& Names, float& OutValue)
    {
        for (const FEngineSimulatorScriptParameter& Parameter : Analysis.Parameters)
        {
            for (const FString& Name : Names)
            {
                if (!Parameter.ParameterName.Equals(Name, ESearchCase::IgnoreCase)) continue;
                FString NumericPart = Parameter.RawValue;
                const int32 ExpressionMarker = NumericPart.Find(TEXT("*"));
                if (ExpressionMarker != INDEX_NONE) NumericPart.LeftInline(ExpressionMarker);
                NumericPart.TrimStartAndEndInline();
                float Value = 0.0f;
                if (!FDefaultValueHelper::ParseFloat(*NumericPart, Value)) return false;
                if (Parameter.UnitName.Equals(TEXT("bar"), ESearchCase::IgnoreCase)) Value *= 100.0f;
                else if (Parameter.UnitName.Equals(TEXT("psi"), ESearchCase::IgnoreCase)) Value *= 6.894757f;
                OutValue = FMath::Max(0.0f, Value);
                return true;
            }
        }
        return false;
    }

    bool TryReadIntegerArrayParameter(const FEngineSimulatorScriptAnalysis& Analysis, const FString& Name, TArray<int32>& OutValues)
    {
        for (const FEngineSimulatorScriptParameter& Parameter : Analysis.Parameters)
        {
            if (!Parameter.ParameterName.Equals(Name, ESearchCase::IgnoreCase)) continue;
            FString List = Parameter.RawValue;
            List.TrimStartAndEndInline();
            if (List.StartsWith(TEXT("[")) && List.EndsWith(TEXT("]")))
            {
                List = List.Mid(1, List.Len() - 2);
            }
            TArray<FString> Tokens;
            List.ParseIntoArray(Tokens, TEXT(","), true);
            if (Tokens.Num() == 0) return false;
            TArray<int32> Parsed;
            for (FString Token : Tokens)
            {
                Token.TrimStartAndEndInline();
                int32 Value = 0;
                if (!FDefaultValueHelper::ParseInt(*Token, Value)) return false;
                Parsed.Add(Value);
            }
            OutValues = MoveTemp(Parsed);
            return true;
        }
        return false;
    }

    void ExtractImpulseResponseFiles(const FString& Source, TArray<FString>& OutFiles)
    {
        OutFiles.Reset();
        int32 SearchPosition = 0;
        while (SearchPosition < Source.Len())
        {
            const int32 CallPosition = Source.Find(TEXT("impulse_response"), ESearchCase::IgnoreCase, ESearchDir::FromStart, SearchPosition);
            if (CallPosition == INDEX_NONE) break;
            const int32 CallEnd = Source.Find(TEXT(")"), ESearchCase::IgnoreCase, ESearchDir::FromStart, CallPosition);
            if (CallEnd == INDEX_NONE) break;
            const int32 FilenamePosition = Source.Find(TEXT("filename:"), ESearchCase::IgnoreCase, ESearchDir::FromStart, CallPosition);
            if (FilenamePosition != INDEX_NONE && FilenamePosition < CallEnd)
            {
                const int32 QuoteStart = Source.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, FilenamePosition);
                if (QuoteStart != INDEX_NONE && QuoteStart < CallEnd)
                {
                    const int32 QuoteEnd = Source.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, QuoteStart + 1);
                    if (QuoteEnd != INDEX_NONE && QuoteEnd <= CallEnd)
                    {
                        const FString FileName = Source.Mid(QuoteStart + 1, QuoteEnd - QuoteStart - 1);
                        if (!FileName.IsEmpty()) OutFiles.AddUnique(FileName);
                    }
                }
            }
            SearchPosition = CallEnd + 1;
        }
    }

    FString ResolveSourceScript(const UVehicleDataAsset& Asset, const FString& RuntimeRoot)
    {
        if (FPaths::FileExists(Asset.EngineSimulatorScriptFile)) return Asset.EngineSimulatorScriptFile;
        if (!RuntimeRoot.IsEmpty())
        {
            const FString InAssets = FPaths::Combine(RuntimeRoot, TEXT("assets"), Asset.EngineSimulatorScriptFile);
            if (FPaths::FileExists(InAssets)) return InAssets;
        }
        return FString();
    }

    FString SafeAssetName(const UVehicleDataAsset& Asset)
    {
        const FString DisplayName = Asset.DisplayName.ToString();
        const FString Raw = DisplayName.IsEmpty() ? TEXT("VehicleEngine") : DisplayName;
        return FPaths::MakeValidFileName(Raw, TEXT('_'));
    }

    bool CopyDirectoryContents(const FString& DestinationRoot, const FString& SourceRoot)
    {
        TArray<FString> Files;
        IFileManager::Get().FindFilesRecursive(Files, *SourceRoot, TEXT("*"), true, false);
        for (const FString& SourceFile : Files)
        {
            const FString RelativePath = SourceFile.Mid(SourceRoot.Len()).RightChop(1);
            const FString DestinationFile = FPaths::Combine(DestinationRoot, RelativePath);
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(DestinationFile), true);
            if (IFileManager::Get().Copy(*DestinationFile, *SourceFile, true, true) != COPY_OK)
            {
                return false;
            }
        }
        return true;
    }

    bool IsRuntimeLayoutValid(const FString& Root)
    {
        return FPaths::FileExists(FPaths::Combine(Root, TEXT("assets"), TEXT("main.mr"))) &&
               (FPaths::FileExists(FPaths::Combine(Root, TEXT("bin"), TEXT("engine-sim-app.exe"))) ||
                FPaths::FileExists(FPaths::Combine(Root, TEXT("bin"), TEXT("engine-sim-app"))));
    }
}

FEngineSimulatorExportResult UEngineSimulatorIntegrationService::ExportForReview(UVehicleDataAsset* VehicleAsset, const FString& ReviewDirectory, bool bSaveAsReviewFile)
{
    FEngineSimulatorExportResult Result;
    if (!VehicleAsset)
    {
        Result.Errors.Add(TEXT("VehicleDataAsset is null."));
        return Result;
    }
    FString RuntimeRoot = VehicleAsset->EngineSimulatorRuntimeRoot;
    if (RuntimeRoot.IsEmpty())
    {
        RuntimeRoot = GetBundledRuntimeRoot();
        if (!RuntimeRoot.IsEmpty())
            Result.Warnings.Add(TEXT("Using the Engine Simulator runtime bundled with the plugin."));
    }
    if (RuntimeRoot.IsEmpty())
    {
        Result.Errors.Add(TEXT("EngineSimulatorRuntimeRoot is not configured and the bundled Engine Simulator runtime was not found."));
        return Result;
    }
    if (!FPaths::DirectoryExists(RuntimeRoot))
    {
        Result.Errors.Add(TEXT("Configured Engine Simulator runtime folder does not exist."));
        return Result;
    }
    const FString SourceFile = ResolveSourceScript(*VehicleAsset, RuntimeRoot);
    if (SourceFile.IsEmpty())
    {
        Result.Errors.Add(TEXT("EngineSimulatorScriptFile does not resolve to an existing .mr script."));
        return Result;
    }
    if (!SourceFile.EndsWith(TEXT(".mr"), ESearchCase::IgnoreCase))
    {
        Result.Errors.Add(TEXT("Engine Simulator source must be an .mr script."));
        return Result;
    }

    FString Source;
    if (!FFileHelper::LoadFileToString(Source, *SourceFile))
    {
        Result.Errors.Add(TEXT("Failed to read the configured Engine Simulator source script."));
        return Result;
    }

    const FEngineSimulatorScriptAnalysis Analysis = UEngineSimulatorScriptAnalyzer::AnalyzeScriptText(Source);
    VehicleAsset->Modify();
    VehicleAsset->EngineSimulatorSourceScript = Source;
    VehicleAsset->EngineSimulatorAnalysis = Analysis;
    VehicleAsset->EngineSimulatorAnalysisUtc = FDateTime::UtcNow().ToIso8601();
    if (!Analysis.bSyntaxValid)
    {
        Result.Errors.Append(Analysis.Errors);
        Result.Errors.Add(TEXT("Engine Simulator source syntax validation failed; export was refused."));
        VehicleAsset->MarkPackageDirty();
        return Result;
    }
    Result.UnsupportedParameters.Append(Analysis.UnsupportedParameters);
    Result.Warnings.Append(Analysis.Warnings);

    const FEngineSimulatorAuthoringData& Settings = VehicleAsset->EngineSimulatorSettings;
    VehicleAsset->KsRacingEngineAudio.CylinderCount = FMath::Max(1, Settings.CylinderCount);
    VehicleAsset->KsRacingEngineAudio.FiringOrder = Settings.FiringOrder;
    VehicleAsset->KsRacingEngineAudio.bHasTurbocharger = Settings.bHasTurbocharger;
    VehicleAsset->KsRacingEngineAudio.TurboMaximumBoostKpa = FMath::Max(0.0f, Settings.TurbochargerBoostKpa);
    VehicleAsset->KsRacingEngineAudio.OriginalScript = Source;
    VehicleAsset->KsRacingEngineAudio.Source = EKsRacingAudioDataSource::EngineSimulatorParsed;
    VehicleAsset->KsRacingEngineAudio.Warnings.Reset();
    VehicleAsset->KsRacingEngineAudio.Warnings.Append(Analysis.Warnings);
    VehicleAsset->KsRacingEngineAudio.Warnings.Append(Analysis.UnsupportedParameters);
    VehicleAsset->KsRacingEngineAudio.Warnings.Add(TEXT("This is parsed Engine Simulator parameter data; it is not generated audio and does not replace Engine Simulator audio output."));
    ExtractImpulseResponseFiles(Source, VehicleAsset->KsRacingEngineAudio.EngineSimulatorImpulseResponseFiles);
    if (VehicleAsset->KsRacingEngineAudio.EngineSimulatorImpulseResponseFiles.Num() > 0)
        Result.SupportedParameters.Add(TEXT("audio impulse response references"));
    TArray<int32> ParsedFiringOrder;
    if (TryReadIntegerArrayParameter(Analysis, TEXT("firing_order"), ParsedFiringOrder))
        VehicleAsset->KsRacingEngineAudio.FiringOrder = ParsedFiringOrder;
    float ParsedTurboValue = 0.0f;
    TArray<FString> TurboInertiaNames = { TEXT("turbo_inertia"), TEXT("turbine_inertia") };
    if (TryReadScalarParameter(Analysis, TurboInertiaNames, ParsedTurboValue))
        VehicleAsset->KsRacingEngineAudio.TurboInertia = ParsedTurboValue;
    TArray<FString> TurboBoostNames = { TEXT("turbo_maximum_boost_kpa"), TEXT("maximum_boost_kpa") };
    if (TryReadScalarParameter(Analysis, TurboBoostNames, ParsedTurboValue))
        VehicleAsset->KsRacingEngineAudio.TurboMaximumBoostKpa = ParsedTurboValue;
    TArray<FString> ExhaustLengthNames = { TEXT("exhaust_primary_length"), TEXT("exhaust_length"), TEXT("primary_length") };
    TArray<FString> ExhaustDiameterNames = { TEXT("exhaust_primary_diameter"), TEXT("exhaust_diameter"), TEXT("primary_diameter") };
    TArray<FString> IntakeLengthNames = { TEXT("intake_length"), TEXT("intake_runner_length") };
    TArray<FString> IntakeDiameterNames = { TEXT("intake_diameter"), TEXT("intake_runner_diameter") };
    float ParsedLength = 0.0f;
    if (TryReadLengthParameter(Analysis, ExhaustLengthNames, ParsedLength))
        VehicleAsset->KsRacingEngineAudio.ExhaustPrimaryLengthMeters = ParsedLength;
    if (TryReadLengthParameter(Analysis, ExhaustDiameterNames, ParsedLength))
        VehicleAsset->KsRacingEngineAudio.ExhaustPrimaryDiameterMeters = ParsedLength;
    if (TryReadLengthParameter(Analysis, IntakeLengthNames, ParsedLength))
        VehicleAsset->KsRacingEngineAudio.IntakeLengthMeters = ParsedLength;
    if (TryReadLengthParameter(Analysis, IntakeDiameterNames, ParsedLength))
        VehicleAsset->KsRacingEngineAudio.IntakeDiameterMeters = ParsedLength;
    if (ReplaceLabelValue(Source, TEXT("bore"), FString::SanitizeFloat(Settings.BoreMillimeters), TEXT("mm")))
        Result.SupportedParameters.Add(TEXT("bore"));
    else
        Result.UnsupportedParameters.Add(TEXT("bore: source script has no replaceable label"));
    if (ReplaceLabelValue(Source, TEXT("stroke"), FString::SanitizeFloat(Settings.StrokeMillimeters), TEXT("mm")))
        Result.SupportedParameters.Add(TEXT("stroke"));
    else
        Result.UnsupportedParameters.Add(TEXT("stroke: source script has no replaceable label"));

    const FString Redline = FString::SanitizeFloat(Settings.RedlineRpm);
    const int32 RedlinePosition = Source.Find(TEXT("redline:"), ESearchCase::IgnoreCase, ESearchDir::FromStart);
    if (RedlinePosition != INDEX_NONE)
    {
        const int32 ValueStart = RedlinePosition + 8;
        const int32 ValueEnd = Source.Find(TEXT(" * units.rpm"), ESearchCase::IgnoreCase, ESearchDir::FromStart, ValueStart);
        if (ValueEnd != INDEX_NONE)
        {
            Source.RemoveAt(ValueStart, ValueEnd - ValueStart);
            Source.InsertAt(ValueStart, FString::Printf(TEXT(" %s"), *Redline));
            Result.SupportedParameters.Add(TEXT("redline"));
        }
    }
    if (!Result.SupportedParameters.Contains(TEXT("redline")))
        Result.UnsupportedParameters.Add(TEXT("redline: source script has no replaceable engine parameter"));

    Result.UnsupportedParameters.Add(TEXT("compression_ratio: Engine Simulator source exposes compression_height, not a direct compression-ratio input; no value was fabricated"));
    Result.UnsupportedParameters.Add(TEXT("connecting_rod, crankshaft, piston, camshaft, valve, intake, exhaust, ignition, turbocharger: source-specific graph editing is not inferred; existing source graph is preserved"));
    if (Settings.bHasTurbocharger)
        Result.Warnings.Add(TEXT("Turbocharger settings were not written because this Engine Simulator source graph does not expose a verified turbocharger node."));
    if (VehicleAsset->EngineSimulatorEngineNode.IsEmpty())
        Result.Warnings.Add(TEXT("EngineSimulatorEngineNode is empty; the generated main script will use the source script's public main node."));

    GReviewDirectory = ReviewDirectory.IsEmpty() ? FPaths::ProjectSavedDir() : ReviewDirectory;
    const FString Root = FPaths::Combine(GReviewDirectory, TEXT("EngineSimulatorReview"), SafeAssetName(*VehicleAsset));
    const FString StageRoot = FPaths::Combine(Root, TEXT("Runtime"));
    if (!CopyDirectoryContents(StageRoot, RuntimeRoot))
    {
        Result.Errors.Add(TEXT("Failed to create the isolated Engine Simulator review runtime."));
        return Result;
    }
    const FString RelativeScript = FString::Printf(TEXT("engines/machine_make_tool/%s.mr"), *SafeAssetName(*VehicleAsset));
    const FString GeneratedScript = FPaths::Combine(StageRoot, TEXT("assets"), RelativeScript);
    const FString GeneratedMain = FPaths::Combine(StageRoot, TEXT("assets"), TEXT("main.mr"));
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(GeneratedScript), true);
    const FString Header = FString::Printf(TEXT("// Generated by Machine Make Tool for review only.\n// Source: %s\n// Compression ratio: %.6f (not applied; source-specific conversion required).\n// Cylinder count: %d (not applied; source graph preserved).\n"), *SourceFile, Settings.CompressionRatio, Settings.CylinderCount);
    if (!FFileHelper::SaveStringToFile(Header + Source, *GeneratedScript))
    {
        Result.Errors.Add(TEXT("Failed to write generated Engine Simulator script."));
        return Result;
    }
    FString MainText = FString::Printf(TEXT("import \"engine_sim.mr\"\nimport \"themes/default.mr\"\nimport \"%s\"\nuse_default_theme()\n"), *RelativeScript);
    if (Source.Contains(TEXT("public node main")))
    {
        if (!VehicleAsset->EngineSimulatorEngineNode.IsEmpty())
            Result.Warnings.Add(TEXT("EngineSimulatorEngineNode was not substituted because the source script already owns a public main node."));
        MainText += TEXT("main()\n");
    }
    else if (!VehicleAsset->EngineSimulatorEngineNode.IsEmpty())
    {
        MainText += FString::Printf(TEXT("public node main {\n    set_engine(%s())\n}\nmain()\n"), *VehicleAsset->EngineSimulatorEngineNode);
    }
    else
    {
        Result.Errors.Add(TEXT("Source script has no public main node and EngineSimulatorEngineNode is empty; automatic loading was refused."));
        return Result;
    }
    if (!FFileHelper::SaveStringToFile(MainText, *GeneratedMain))
    {
        Result.Errors.Add(TEXT("Failed to write generated Engine Simulator main.mr."));
        return Result;
    }

    UEngineSimulatorBridge::RecalculateOutputCurve(VehicleAsset->EngineOutputCurve, EEngineDataSource::Unknown, true);
    VehicleAsset->EngineOutputSummary = UEngineSimulatorBridge::CalculateOutputSummary(VehicleAsset->EngineOutputCurve);

    Result.GeneratedScriptFile = GeneratedScript;
    Result.GeneratedMainFile = GeneratedMain;
    Result.bSucceeded = true;
    GStageRoot = StageRoot;
    GLastError.Reset();
    VehicleAsset->Modify();
    VehicleAsset->EngineSimulatorLastExportPath = GeneratedScript;
    VehicleAsset->EngineSimulatorLastExportUtc = FDateTime::UtcNow().ToIso8601();
    VehicleAsset->EngineSimulatorSyncState = bSaveAsReviewFile ? TEXT("Review file generated; formal asset unchanged") : TEXT("Generated");
    VehicleAsset->MarkPackageDirty();
    return Result;
}

FEngineSimulatorExportResult UEngineSimulatorIntegrationService::SaveReviewCopy(UVehicleDataAsset* VehicleAsset, const FString& DestinationDirectory)
{
    FEngineSimulatorExportResult Result;
    if (!VehicleAsset)
    {
        Result.Errors.Add(TEXT("VehicleDataAsset is null."));
        return Result;
    }
    if (DestinationDirectory.IsEmpty())
    {
        Result.Errors.Add(TEXT("A destination directory is required to save a review copy."));
        return Result;
    }

    // ExportForReview is shared with the normal export operation and records
    // analysis/export metadata. A review copy must not alter the formal asset,
    // so preserve and restore every field touched by that shared path.
    const FString OriginalSourceScript = VehicleAsset->EngineSimulatorSourceScript;
    const FEngineSimulatorScriptAnalysis OriginalAnalysis = VehicleAsset->EngineSimulatorAnalysis;
    const FString OriginalAnalysisUtc = VehicleAsset->EngineSimulatorAnalysisUtc;
    const FKsRacingEngineAudioData OriginalAudioData = VehicleAsset->KsRacingEngineAudio;
    const TArray<FEngineOutputPoint> OriginalOutputCurve = VehicleAsset->EngineOutputCurve;
    const FEngineOutputSummary OriginalOutputSummary = VehicleAsset->EngineOutputSummary;
    const FString OriginalLastExportPath = VehicleAsset->EngineSimulatorLastExportPath;
    const FString OriginalLastExportUtc = VehicleAsset->EngineSimulatorLastExportUtc;
    const FString OriginalSyncState = VehicleAsset->EngineSimulatorSyncState;
    UPackage* Package = VehicleAsset->GetOutermost();
    const bool bWasPackageDirty = Package && Package->IsDirty();

    Result = ExportForReview(VehicleAsset, DestinationDirectory, true);

    VehicleAsset->Modify();
    VehicleAsset->EngineSimulatorSourceScript = OriginalSourceScript;
    VehicleAsset->EngineSimulatorAnalysis = OriginalAnalysis;
    VehicleAsset->EngineSimulatorAnalysisUtc = OriginalAnalysisUtc;
    VehicleAsset->KsRacingEngineAudio = OriginalAudioData;
    VehicleAsset->EngineOutputCurve = OriginalOutputCurve;
    VehicleAsset->EngineOutputSummary = OriginalOutputSummary;
    VehicleAsset->EngineSimulatorLastExportPath = OriginalLastExportPath;
    VehicleAsset->EngineSimulatorLastExportUtc = OriginalLastExportUtc;
    VehicleAsset->EngineSimulatorSyncState = OriginalSyncState;
    if (Package)
    {
        Package->SetDirtyFlag(bWasPackageDirty);
    }
    return Result;
}

FEngineSimulatorExportResult UEngineSimulatorIntegrationService::OpenInEngineSimulator(UVehicleDataAsset* VehicleAsset, const FString& ReviewDirectory)
{
    FEngineSimulatorExportResult Result = ExportForReview(VehicleAsset, ReviewDirectory, true);
    if (!Result.bSucceeded) return Result;
    const FString StageRoot = FPaths::GetPath(FPaths::GetPath(Result.GeneratedMainFile));
    const FString Executable = FPaths::FileExists(FPaths::Combine(StageRoot, TEXT("bin"), TEXT("engine-sim-app.exe")))
        ? FPaths::Combine(StageRoot, TEXT("bin"), TEXT("engine-sim-app.exe"))
        : FPaths::Combine(StageRoot, TEXT("bin"), TEXT("engine-sim-app"));
    if (!IsRuntimeLayoutValid(StageRoot))
    {
        Result.bSucceeded = false;
        Result.Errors.Add(TEXT("The staged Engine Simulator runtime is incomplete; no process was started."));
        return Result;
    }
    if (GEngineSimulatorProcess.IsValid() && FPlatformProcess::IsProcRunning(GEngineSimulatorProcess))
    {
        FPlatformProcess::TerminateProc(GEngineSimulatorProcess, true);
        FPlatformProcess::CloseProc(GEngineSimulatorProcess);
        GEngineSimulatorProcess = FProcHandle();
    }
    GEngineSimulatorProcess = FPlatformProcess::CreateProc(*Executable, TEXT(""), true, false, false, nullptr, 0, *FPaths::GetPath(Executable), nullptr);
    if (!GEngineSimulatorProcess.IsValid())
    {
        Result.bSucceeded = false;
        GLastError = TEXT("Failed to start the staged Engine Simulator process.");
        Result.Errors.Add(TEXT("Failed to start the staged Engine Simulator process."));
        return Result;
    }
    GStageRoot = StageRoot;
    GLoadedScript = Result.GeneratedScriptFile;
    GLastError.Reset();
    return Result;
}

FEngineSimulatorRuntimeStatus UEngineSimulatorIntegrationService::GetRuntimeStatus(const UVehicleDataAsset* VehicleAsset)
{
    FEngineSimulatorRuntimeStatus Status;
    Status.bRunning = GEngineSimulatorProcess.IsValid() && FPlatformProcess::IsProcRunning(GEngineSimulatorProcess);
    Status.bRuntimeDetected = VehicleAsset && !VehicleAsset->EngineSimulatorRuntimeRoot.IsEmpty()
        ? IsRuntimeLayoutValid(VehicleAsset->EngineSimulatorRuntimeRoot)
        : IsRuntimeLayoutValid(GetBundledRuntimeRoot());
    Status.RuntimeRoot = VehicleAsset && !VehicleAsset->EngineSimulatorRuntimeRoot.IsEmpty()
        ? VehicleAsset->EngineSimulatorRuntimeRoot
        : GetBundledRuntimeRoot();
    Status.ReviewRuntimeRoot = GStageRoot;
    Status.LoadedMainFile = Status.bRunning ? FPaths::Combine(GStageRoot, TEXT("assets"), TEXT("main.mr")) : FString();
    Status.LoadedEngineScript = Status.bRunning ? GLoadedScript : FString();
    Status.SyncState = VehicleAsset ? VehicleAsset->EngineSimulatorSyncState : TEXT("No vehicle asset");
    Status.ProcessState = Status.bRunning ? TEXT("Process running; script load/calculation not externally confirmed") : TEXT("Stopped");
    Status.LastError = GLastError;
    if (!Status.bRunning && !GStageRoot.IsEmpty()) Status.Warnings.Add(TEXT("Engine Simulator is not running."));
    return Status;
}

bool UEngineSimulatorIntegrationService::ReloadLatestReview(UVehicleDataAsset* VehicleAsset, FString& OutError)
{
    OutError.Reset();
    if (!VehicleAsset) { OutError = TEXT("VehicleDataAsset is null."); return false; }
    const FString ReviewDirectory = GReviewDirectory;
    const FEngineSimulatorExportResult Result = OpenInEngineSimulator(VehicleAsset, ReviewDirectory);
    if (!Result.bSucceeded)
    {
        OutError = FString::Join(Result.Errors, TEXT("; "));
        return false;
    }
    return true;
}

bool UEngineSimulatorIntegrationService::TerminateEngineSimulator(FString& OutError)
{
    OutError.Reset();
    if (!GEngineSimulatorProcess.IsValid() || !FPlatformProcess::IsProcRunning(GEngineSimulatorProcess))
    {
        OutError = TEXT("Engine Simulator is not running.");
        return false;
    }
    FPlatformProcess::TerminateProc(GEngineSimulatorProcess, true);
    FPlatformProcess::CloseProc(GEngineSimulatorProcess);
    GEngineSimulatorProcess = FProcHandle();
    GLoadedScript.Reset();
    GStageRoot.Reset();
    GReviewDirectory.Reset();
    return true;
}

bool UEngineSimulatorIntegrationService::ImportEngineSimulatorResultCsv(UVehicleDataAsset* VehicleAsset, const FString& CsvFile, FString& OutError)
{
    OutError.Reset();
    if (!VehicleAsset)
    {
        OutError = TEXT("VehicleDataAsset is null.");
        return false;
    }
    if (CsvFile.IsEmpty() || !FPaths::FileExists(CsvFile))
    {
        OutError = TEXT("The Engine Simulator result CSV file does not exist.");
        return false;
    }
    FString CsvText;
    if (!FFileHelper::LoadFileToString(CsvText, *CsvFile))
    {
        OutError = TEXT("Failed to read the Engine Simulator result CSV file.");
        return false;
    }
    const FEngineOutputImportResult ImportResult = FEngineSimulatorResultImporter::ImportCsvText(CsvText);
    if (!ImportResult.bSucceeded)
    {
        OutError = FString::Join(ImportResult.Errors, TEXT("; "));
        return false;
    }
    if (!FEngineSimulatorResultImporter::ApplyToAsset(*VehicleAsset, ImportResult, OutError)) return false;
    VehicleAsset->EngineSimulatorResultImportPath = CsvFile;
    VehicleAsset->EngineSimulatorResultImportUtc = FDateTime::UtcNow().ToIso8601();
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UEngineSimulatorIntegrationService::ImportLatestEngineSimulatorResult(UVehicleDataAsset* VehicleAsset, const FString& SearchRoot, FString& OutError)
{
    OutError.Reset();
    if (!VehicleAsset)
    {
        OutError = TEXT("VehicleDataAsset is null.");
        return false;
    }
    const FString Root = SearchRoot.IsEmpty() ? GStageRoot : SearchRoot;
    if (Root.IsEmpty() || !FPaths::DirectoryExists(Root))
    {
        OutError = TEXT("Engine Simulator output search root does not exist.");
        return false;
    }

    TArray<FString> CsvFiles;
    IFileManager::Get().FindFilesRecursive(CsvFiles, *Root, TEXT("*.csv"), true, false);
    CsvFiles.Sort([&](const FString& A, const FString& B)
    {
        return IFileManager::Get().GetTimeStamp(A) > IFileManager::Get().GetTimeStamp(B);
    });
    TArray<FString> CandidateErrors;
    for (const FString& CsvFile : CsvFiles)
    {
        FString CsvText;
        if (!FFileHelper::LoadFileToString(CsvText, *CsvFile)) continue;
        const FEngineOutputImportResult ImportResult = FEngineSimulatorResultImporter::ImportCsvText(CsvText);
        if (!ImportResult.bSucceeded)
        {
            CandidateErrors.Append(ImportResult.Errors);
            continue;
        }
        if (!FEngineSimulatorResultImporter::ApplyToAsset(*VehicleAsset, ImportResult, OutError)) return false;
        VehicleAsset->EngineSimulatorResultImportPath = CsvFile;
        VehicleAsset->EngineSimulatorResultImportUtc = FDateTime::UtcNow().ToIso8601();
        VehicleAsset->EngineSimulatorSyncState = TEXT("Engine Simulator calculated output auto-detected and imported");
        VehicleAsset->MarkPackageDirty();
        return true;
    }
    OutError = CandidateErrors.Num() > 0
        ? FString::Printf(TEXT("No valid Engine Simulator result CSV was found. Candidate errors: %s"), *FString::Join(CandidateErrors, TEXT("; ")))
        : TEXT("No CSV files were found in the Engine Simulator output directory.");
    return false;
}

FEngineSimulatorAudioImportResult UEngineSimulatorIntegrationService::ImportEngineSimulatorAudioAssets(UVehicleDataAsset* VehicleAsset, const FString& DestinationFolder)
{
    FEngineSimulatorAudioImportResult Result;
    if (!VehicleAsset)
    {
        Result.Errors.Add(TEXT("VehicleDataAsset is null."));
        return Result;
    }
    if (DestinationFolder.IsEmpty() || !DestinationFolder.StartsWith(TEXT("/Game/")))
    {
        Result.Errors.Add(TEXT("DestinationFolder must be a valid Unreal content path beginning with /Game/."));
        return Result;
    }
    if (!FModuleManager::Get().IsModuleLoaded(TEXT("AssetTools")))
    {
        Result.Errors.Add(TEXT("Unreal AssetTools subsystem is unavailable."));
        return Result;
    }

    FString RuntimeRoot = VehicleAsset->EngineSimulatorRuntimeRoot;
    if (!FPaths::DirectoryExists(RuntimeRoot)) RuntimeRoot = GetBundledRuntimeRoot();
    if (!FPaths::DirectoryExists(RuntimeRoot))
    {
        Result.Errors.Add(TEXT("Engine Simulator Runtime root was not found."));
        return Result;
    }

    TArray<FString> SourceFiles;
    for (const FString& RelativeFile : VehicleAsset->KsRacingEngineAudio.EngineSimulatorImpulseResponseFiles)
    {
        if (!RelativeFile.EndsWith(TEXT(".wav"), ESearchCase::IgnoreCase))
        {
            Result.Warnings.Add(FString::Printf(TEXT("Skipped non-WAV Engine Simulator audio reference: %s"), *RelativeFile));
            continue;
        }
        const TArray<FString> Candidates = {
            FPaths::Combine(RuntimeRoot, TEXT("es"), TEXT("sound-library"), RelativeFile),
            FPaths::Combine(RuntimeRoot, TEXT("assets"), TEXT("sound-library"), RelativeFile)
        };
        FString ResolvedFile;
        for (const FString& Candidate : Candidates)
        {
            if (FPaths::FileExists(Candidate))
            {
                ResolvedFile = Candidate;
                break;
            }
        }
        if (ResolvedFile.IsEmpty())
        {
            Result.Warnings.Add(FString::Printf(TEXT("Engine Simulator WAV reference was not found: %s"), *RelativeFile));
            continue;
        }
        SourceFiles.AddUnique(ResolvedFile);
    }
    if (SourceFiles.Num() == 0)
    {
        Result.Errors.Add(TEXT("No referenced Engine Simulator WAV files were found to import."));
        return Result;
    }

    const TArray<UObject*> ImportedObjects = FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get().ImportAssets(SourceFiles, DestinationFolder, nullptr, true);
    for (UObject* ImportedObject : ImportedObjects)
    {
        if (!ImportedObject) continue;
        if (!ImportedObject->IsA<USoundWave>())
        {
            Result.Warnings.Add(FString::Printf(TEXT("Imported object is not a SoundWave and was not associated: %s"), *ImportedObject->GetPathName()));
            continue;
        }
        const FString AssetPath = ImportedObject->GetPathName();
        Result.ImportedAssetPaths.AddUnique(AssetPath);
        VehicleAsset->KsRacingEngineAudio.ImportedSoundWaveAssetPaths.AddUnique(AssetPath);
    }
    if (Result.ImportedAssetPaths.Num() == 0)
    {
        Result.Errors.Add(TEXT("Unreal AssetTools imported no SoundWave assets."));
        return Result;
    }
    VehicleAsset->Modify();
    VehicleAsset->KsRacingEngineAudio.Warnings.Add(TEXT("SoundWave assets were imported from Engine Simulator WAV references; this does not prove Engine Simulator generated audio output."));
    VehicleAsset->MarkPackageDirty();
    Result.bSucceeded = true;
    return Result;
}
