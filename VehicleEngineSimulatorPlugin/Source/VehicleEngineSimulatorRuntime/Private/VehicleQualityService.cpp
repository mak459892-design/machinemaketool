#include "VehicleQualityService.h"

#include "VehicleExportService.h"
#include "VehicleManagementService.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    void AddIssue(TArray<FVehicleQualityIssue>& Issues, EVehicleQualitySeverity Severity, const TCHAR* Code, const FString& Message)
    {
        FVehicleQualityIssue Issue;
        Issue.Severity = Severity;
        Issue.Code = Code;
        Issue.Message = Message;
        Issues.Add(Issue);
    }

    bool HasErrors(const TArray<FVehicleQualityIssue>& Issues)
    {
        return Issues.ContainsByPredicate([](const FVehicleQualityIssue& Issue)
        {
            return Issue.Severity == EVehicleQualitySeverity::Error;
        });
    }
}

FString UVehicleQualityService::BuildDeterministicFingerprint(const UVehicleDataAsset* VehicleAsset)
{
    if (!VehicleAsset)
    {
        return TEXT("INVALID");
    }
    FVehicleExportOptions Options;
    Options.OutputFile.Reset();
    Options.bPrettyPrint = false;
    FString Json;
    FString Error;
    if (!FVehicleExportService::ExportJson(*VehicleAsset, Options, Json, Error))
    {
        return TEXT("EXPORT_ERROR");
    }
    return FString::Printf(TEXT("%08X"), FCrc::StrCrc32(*Json));
}

FVehicleQualityReport UVehicleQualityService::ValidateForExport(const UVehicleDataAsset* VehicleAsset, const FVehicleQualitySettings& Settings)
{
    FVehicleQualityReport Report;
    Report.DeterministicFingerprint = BuildDeterministicFingerprint(VehicleAsset);
    if (!VehicleAsset)
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("NULL_ASSET"), TEXT("Vehicle asset is null."));
        return Report;
    }

    Report.PartCount = VehicleAsset->Parts.Num();
    Report.MaterialSlotCount = VehicleAsset->MaterialSlots.Num();
    for (const FTelemetryRecording& Recording : VehicleAsset->TelemetryRecordings)
    {
        Report.TelemetrySampleCount += Recording.Samples.Num();
    }
    if (VehicleAsset->DataVersion <= 0)
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("INVALID_VERSION"), TEXT("DataVersion must be greater than zero."));
    }
    if (VehicleAsset->DisplayName.IsEmpty())
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("MISSING_NAME"), TEXT("Vehicle display name is empty."));
    }
    if (Report.PartCount > Settings.MaxPartCount)
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("PART_LIMIT"), FString::Printf(TEXT("Part count %d exceeds limit %d."), Report.PartCount, Settings.MaxPartCount));
    }
    if (Report.MaterialSlotCount > Settings.MaxMaterialSlotCount)
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("MATERIAL_LIMIT"), FString::Printf(TEXT("Material slot count %d exceeds limit %d."), Report.MaterialSlotCount, Settings.MaxMaterialSlotCount));
    }
    if (Report.TelemetrySampleCount > Settings.MaxTelemetrySamples)
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("TELEMETRY_LIMIT"), FString::Printf(TEXT("Telemetry sample count %lld exceeds limit %lld."), Report.TelemetrySampleCount, Settings.MaxTelemetrySamples));
    }
    if (Settings.bRequireEngineSimulatorReference && (VehicleAsset->EngineSimulatorScriptFile.IsEmpty() || VehicleAsset->EngineSimulatorEngineNode.IsEmpty()))
    {
        AddIssue(Report.Issues, EVehicleQualitySeverity::Error, TEXT("ENGINE_REFERENCE"), TEXT("Engine Simulator script and engine node are required for this export profile."));
    }
    for (const FVehiclePartData& Part : VehicleAsset->Parts)
    {
        if (!Part.Asset)
        {
            AddIssue(Report.Issues, Settings.bRequireResolvedPartAssets ? EVehicleQualitySeverity::Error : EVehicleQualitySeverity::Warning, TEXT("MISSING_PART_ASSET"), FString::Printf(TEXT("Part %s has no resolved Asset reference."), *Part.PartId.ToString()));
        }
    }
    for (const FLiveryLayerData& Layer : VehicleAsset->LiveryLayers)
    {
        if (!Layer.Texture)
        {
            AddIssue(Report.Issues, EVehicleQualitySeverity::Warning, TEXT("MISSING_LIVERY_TEXTURE"), FString::Printf(TEXT("Livery layer %s has no texture."), *Layer.LayerName.ToString()));
        }
    }

    TArray<FVehicleDependencyIssue> DependencyIssues;
    UVehicleManagementService::ValidateDependencies(VehicleAsset, DependencyIssues);
    for (const FVehicleDependencyIssue& Dependency : DependencyIssues)
    {
        AddIssue(Report.Issues, Dependency.bIsError ? EVehicleQualitySeverity::Error : EVehicleQualitySeverity::Warning, TEXT("DEPENDENCY"), Dependency.Subject + TEXT(": ") + Dependency.Message);
    }

    // These checks require generated Unreal mesh metadata, which is intentionally not guessed here.
    AddIssue(Report.Issues, EVehicleQualitySeverity::Warning, TEXT("LOD_UNVERIFIED"), TEXT("LOD coverage cannot be verified from VehicleDataAsset alone; Unreal mesh validation is required."));
    AddIssue(Report.Issues, EVehicleQualitySeverity::Warning, TEXT("COLLISION_UNVERIFIED"), TEXT("Collision geometry cannot be verified from VehicleDataAsset alone; Unreal mesh validation is required."));
    Report.bHasWarnings = Report.Issues.ContainsByPredicate([](const FVehicleQualityIssue& Issue) { return Issue.Severity == EVehicleQualitySeverity::Warning; });
    Report.bPassed = !HasErrors(Report.Issues);
    return Report;
}

FVehiclePackagePlan UVehicleQualityService::BuildPackagePlan(const UVehicleDataAsset* VehicleAsset, const FString& OutputDirectory, const FVehicleQualitySettings& Settings)
{
    FVehiclePackagePlan Plan;
    Plan.OutputDirectory = OutputDirectory;
    Plan.DeterministicFingerprint = BuildDeterministicFingerprint(VehicleAsset);
    const FVehicleQualityReport Report = ValidateForExport(VehicleAsset, Settings);
    Plan.Issues = Report.Issues;
    if (OutputDirectory.IsEmpty())
    {
        AddIssue(Plan.Issues, EVehicleQualitySeverity::Error, TEXT("OUTPUT_DIRECTORY"), TEXT("Output directory is empty."));
        return Plan;
    }
    const FString BaseName = VehicleAsset && !VehicleAsset->DisplayName.IsEmpty() ? VehicleAsset->DisplayName.ToString() : TEXT("VehicleData");
    Plan.JsonOutputFile = FPaths::Combine(OutputDirectory, BaseName + TEXT(".json"));
    Plan.ManifestOutputFile = FPaths::Combine(OutputDirectory, BaseName + TEXT(".manifest.json"));
    if (VehicleAsset)
    {
        TSet<FString> Seen;
        for (const FVehiclePartData& Part : VehicleAsset->Parts)
        {
            if (Part.Asset && !Seen.Contains(Part.Asset->GetPathName()))
            {
                Plan.DependencyPaths.Add(Part.Asset->GetPathName());
                Seen.Add(Part.Asset->GetPathName());
            }
        }
        for (const FMaterialSlotData& Material : VehicleAsset->MaterialSlots)
        {
            if (Material.Material && !Seen.Contains(Material.Material->GetPathName()))
            {
                Plan.DependencyPaths.Add(Material.Material->GetPathName());
                Seen.Add(Material.Material->GetPathName());
            }
        }
    }
    Plan.bCanExport = !HasErrors(Plan.Issues);
    return Plan;
}

bool UVehicleQualityService::ExportJsonAndManifest(const UVehicleDataAsset* VehicleAsset, const FString& OutputDirectory, const FVehicleQualitySettings& Settings, FString& OutError)
{
    OutError.Reset();
    const FVehiclePackagePlan Plan = BuildPackagePlan(VehicleAsset, OutputDirectory, Settings);
    if (!Plan.bCanExport || !VehicleAsset)
    {
        OutError = TEXT("Quality validation failed; package was not written.");
        return false;
    }
    IFileManager::Get().MakeDirectory(*OutputDirectory, true);
    FVehicleExportOptions Options;
    Options.OutputFile = Plan.JsonOutputFile;
    FString Json;
    if (!FVehicleExportService::ExportJson(*VehicleAsset, Options, Json, OutError))
    {
        return false;
    }

    TSharedPtr<FJsonObject> Manifest = MakeShared<FJsonObject>();
    Manifest->SetStringField(TEXT("schema"), TEXT("VehiclePackageManifest-1"));
    Manifest->SetStringField(TEXT("asset_path"), VehicleAsset->GetPathName());
    Manifest->SetStringField(TEXT("fingerprint"), Plan.DeterministicFingerprint);
    Manifest->SetStringField(TEXT("json_file"), Plan.JsonOutputFile);
    TArray<TSharedPtr<FJsonValue>> Dependencies;
    for (const FString& Path : Plan.DependencyPaths)
    {
        Dependencies.Add(MakeShared<FJsonValueString>(Path));
    }
    Manifest->SetArrayField(TEXT("dependencies"), Dependencies);
    FString ManifestText;
    TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&ManifestText);
    if (!FJsonSerializer::Serialize(Manifest.ToSharedRef(), Writer) || !Writer->Close() || !FFileHelper::SaveStringToFile(ManifestText, *Plan.ManifestOutputFile))
    {
        OutError = TEXT("Failed to write vehicle package manifest.");
        return false;
    }
    return true;
}

TArray<FVehicleQualityReport> UVehicleQualityService::ValidateBatch(const TArray<UVehicleDataAsset*>& VehicleAssets, const FVehicleQualitySettings& Settings)
{
    TArray<FVehicleQualityReport> Results;
    Results.Reserve(VehicleAssets.Num());
    for (const UVehicleDataAsset* Asset : VehicleAssets)
    {
        Results.Add(ValidateForExport(Asset, Settings));
    }
    return Results;
}
