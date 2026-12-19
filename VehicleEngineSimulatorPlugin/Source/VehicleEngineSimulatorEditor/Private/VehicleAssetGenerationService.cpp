#include "VehicleAssetGenerationService.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"

namespace
{
    void AddFeature(FVehicleAssetGenerationResult& Result, bool bEnabled, const TCHAR* Feature, const TCHAR* Detail)
    {
        if (bEnabled)
        {
            Result.GeneratedFeatureReport.Add(FString::Printf(TEXT("%s: %s"), Feature, Detail));
        }
    }
}

FVehicleAssetGenerationResult UVehicleAssetGenerationService::BuildGenerationPlan(const FVehicleAssetGenerationOptions& Options)
{
    FVehicleAssetGenerationResult Result;
    const FKn5ConverterValidation Validation = UKn5ConverterBridge::ValidateSettings(Options.ConverterSettings);
    Result.bCanRun = Validation.bValid && !Options.InputFolder.IsEmpty();
    Result.Errors.Append(Validation.Errors);
    Result.Warnings.Append(Validation.Warnings);
    if (Options.InputFolder.IsEmpty())
    {
        Result.Errors.Add(TEXT("InputFolder is empty."));
    }

    Result.ConverterCommand = UKn5ConverterBridge::BuildTrackConvertCommand(Options.ConverterSettings, Options.InputFolder);
    const FString ManifestPath = FPaths::Combine(Options.ConverterSettings.OutputDirectory, TEXT("manifest.json"));
    Result.UnrealImportCommand = UKn5ConverterBridge::BuildUnrealImportCommand(Options.ConverterSettings, ManifestPath);

    AddFeature(Result, Options.bGenerateStaticMeshes, TEXT("Static Mesh generation"), TEXT("KN5 meshes are exported to GLB and imported by the Unreal Editor script."));
    AddFeature(Result, Options.bGenerateSkinnedMesh, TEXT("Skinned Mesh generation"), TEXT("Skinned KN5 data is preserved in the conversion report; the supplied backend falls back to bind-pose static meshes."));
    AddFeature(Result, Options.bGenerateTextures, TEXT("Texture Asset generation"), TEXT("Embedded textures are decoded to PNG or retained in a supported source format."));
    AddFeature(Result, Options.bGenerateMaterialInstances, TEXT("Material Instance generation"), TEXT("KN5 shader properties are mapped to Unreal master materials and instances."));
    AddFeature(Result, Options.bGenerateVehicleBlueprint, TEXT("Vehicle Blueprint generation"), TEXT("Car manifests are imported into the Chaos Vehicle asset pipeline."));
    AddFeature(Result, Options.bApplyLiveries, TEXT("Livery application"), TEXT("Car skin textures are applied by the Unreal import script."));
    AddFeature(Result, Options.bExportGlb, TEXT("glTF/GLB export"), TEXT("The converter writes one GLB per converted mesh."));
    return Result;
}

FVehicleAssetGenerationResult UVehicleAssetGenerationService::ExecuteConversion(const FVehicleAssetGenerationOptions& Options)
{
    FVehicleAssetGenerationResult Result = BuildGenerationPlan(Options);
    if (!Result.bCanRun)
    {
        return Result;
    }

    FString Args = FString::Printf(TEXT("%s %s %s"),
        *FPaths::ConvertRelativePathToFull(FPaths::Combine(Options.ConverterSettings.ConverterRoot, TEXT("kn5conv.py"))),
        *FPaths::ConvertRelativePathToFull(Options.InputFolder),
        *FPaths::ConvertRelativePathToFull(Options.ConverterSettings.OutputDirectory));
    if (Options.ConverterSettings.bIncludeInactive) Args += TEXT(" --include-inactive");
    if (Options.ConverterSettings.bVerbose) Args += TEXT(" -v");

    uint32 ProcessId = 0;
    void* ReadPipe = nullptr;
    void* WritePipe = nullptr;
    FPlatformProcess::CreatePipe(ReadPipe, WritePipe);
    FProcHandle Process = FPlatformProcess::CreateProc(
        *Options.ConverterSettings.PythonExecutable,
        *Args,
        true,
        false,
        false,
        &ProcessId,
        0,
        nullptr,
        WritePipe,
        nullptr);
    Result.bProcessStarted = Process.IsValid();
    if (!Result.bProcessStarted)
    {
        Result.Errors.Add(TEXT("Could not start the KN5 converter process."));
        FPlatformProcess::ClosePipe(ReadPipe, WritePipe);
        return Result;
    }

    FPlatformProcess::WaitForProc(Process);
    int32 ReturnCode = INDEX_NONE;
    FPlatformProcess::GetProcReturnCode(Process, &ReturnCode);
    Result.ReturnCode = ReturnCode;
    const FString Output = FPlatformProcess::ReadPipe(ReadPipe);
    if (!Output.IsEmpty())
    {
        Result.GeneratedFeatureReport.Add(Output);
    }
    if (ReturnCode != 0)
    {
        Result.Errors.Add(FString::Printf(TEXT("KN5 converter exited with code %d."), ReturnCode));
    }
    else
    {
        Result.Warnings.Add(TEXT("Conversion completed. Run UnrealImportCommand in the Unreal Editor Output Log to create Unreal Assets."));
    }
    FPlatformProcess::CloseProc(Process);
    FPlatformProcess::ClosePipe(ReadPipe, WritePipe);
    return Result;
}
