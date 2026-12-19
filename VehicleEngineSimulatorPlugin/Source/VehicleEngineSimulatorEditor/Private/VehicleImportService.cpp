#include "VehicleImportService.h"

#include "AssetToolsModule.h"
#include "Editor.h"
#include "Kn5Reader.h"
#include "Modules/ModuleManager.h"
#include "Misc/Paths.h"

namespace
{
    FString GetImportFormat(const FString& Filename)
    {
        const FString Extension = FPaths::GetExtension(Filename, false).ToLower();
        if (Extension == TEXT("kn5")) return TEXT("KN5");
        if (Extension == TEXT("fbx")) return TEXT("FBX");
        if (Extension == TEXT("obj")) return TEXT("OBJ");
        if (Extension == TEXT("gltf")) return TEXT("glTF");
        if (Extension == TEXT("glb")) return TEXT("GLB");
        return TEXT("Unknown");
    }

    FName MakeUniquePartId(const UVehicleDataAsset* Asset, const FString& RawName)
    {
        FString Base = RawName.IsEmpty() ? TEXT("ImportedPart") : RawName;
        Base.ReplaceInline(TEXT(" "), TEXT("_"));
        FName Candidate(*Base);
        int32 Suffix = 2;
        while (Asset && Asset->Parts.ContainsByPredicate([Candidate](const FVehiclePartData& Part) { return Part.PartId == Candidate; }))
        {
            Candidate = FName(*FString::Printf(TEXT("%s_%d"), *Base, Suffix++));
        }
        return Candidate;
    }

    int32 AppendKn5Parts(UVehicleDataAsset* Asset, const FKn5NodeRecord& Node, FName ParentId, bool bIncludeInactive)
    {
        if (!Asset) return 0;
        if (!bIncludeInactive && !Node.bActive) return 0;
        FName CurrentParent = ParentId;
        int32 Added = 0;
        const bool bRenderableMesh = Node.NodeClass == 2 || Node.NodeClass == 3;
        if (bRenderableMesh && Node.bRenderable)
        {
            FVehiclePartData Part;
            Part.PartId = MakeUniquePartId(Asset, Node.Name);
            Part.ParentPartId = ParentId;
            Part.Category = Node.NodeClass == 3 ? FName(TEXT("SkinnedMesh")) : FName(TEXT("StaticMesh"));
            Part.LocalTransform = FTransform(Node.LocalTransform);
            Part.bVisible = Node.bVisible;
            Asset->Parts.Add(MoveTemp(Part));
            CurrentParent = Asset->Parts.Last().PartId;
            ++Added;
        }
        for (const FKn5NodeRecord& Child : Node.Children)
        {
            Added += AppendKn5Parts(Asset, Child, CurrentParent, bIncludeInactive);
        }
        return Added;
    }
}

bool UVehicleImportService::IsSupportedExtension(const FString& Filename)
{
    return GetImportFormat(Filename) != TEXT("Unknown");
}

FVehicleImportAnalysis UVehicleImportService::AnalyzeSource(const FVehicleImportSettings& Settings)
{
    FVehicleImportAnalysis Result;
    Result.NormalizedSourceFile = FPaths::ConvertRelativePathToFull(Settings.SourceFile);
    Result.Format = GetImportFormat(Result.NormalizedSourceFile);
    Result.bSupported = Result.Format != TEXT("Unknown");
    Result.RecommendedDestination = FPaths::Combine(Settings.DestinationFolder, FPaths::GetBaseFilename(Settings.SourceFile));

    if (Settings.SourceFile.IsEmpty())
    {
        Result.Errors.Add(TEXT("Import source file is empty."));
        return Result;
    }
    if (!Result.bSupported)
    {
        Result.Errors.Add(TEXT("Unsupported vehicle model format. Supported formats: KN5, FBX, OBJ, glTF, GLB."));
        return Result;
    }
    if (!FPaths::FileExists(Result.NormalizedSourceFile))
    {
        Result.Errors.Add(TEXT("Import source file does not exist."));
        return Result;
    }

    if (Result.Format == TEXT("KN5"))
    {
        FKn5Document Document;
        FKn5ReadReport Report;
        if (!FKn5Reader::ReadFile(Result.NormalizedSourceFile, Document, Report, false))
        {
            Result.Errors.Append(Report.Errors);
            Result.Warnings.Append(Report.Warnings);
            if (Report.bProtected)
            {
                Result.Errors.Add(TEXT("Protected or encrypted KN5 files are intentionally rejected."));
            }
            return Result;
        }
        Result.MeshCount = Report.MeshCount;
        Result.SkinnedMeshCount = Report.SkinnedMeshCount;
        Result.MaterialCount = Report.MaterialCount;
        Result.Warnings.Append(Report.Warnings);
        if (Report.bProtected)
        {
            Result.Errors.Add(TEXT("Protected or encrypted KN5 files are intentionally rejected."));
            return Result;
        }
        if (!Report.bHeaderRecognized)
        {
            Result.Errors.Add(TEXT("KN5 header was not recognized."));
            return Result;
        }
        if (Settings.bCreatePartsFromNodes)
        {
            Result.Warnings.Add(TEXT("KN5 node hierarchy will be proposed as vehicle parts; source data is not overwritten."));
        }
    }
    else
    {
        Result.Warnings.Add(FString::Printf(TEXT("%s analysis is delegated to Unreal Editor import factories; no geometry is guessed by this service."), *Result.Format));
    }

    if (Settings.bAdjustPivot)
    {
        Result.Warnings.Add(TEXT("Pivot adjustment is planned and requires an explicit Editor import operation."));
    }
    if (Settings.bMirrorLeftRightParts)
    {
        Result.Warnings.Add(TEXT("Left/right mirroring is planned; no automatic duplicate parts are created during analysis."));
    }
    Result.bCanImport = Result.Errors.IsEmpty();
    return Result;
}

FVehicleImportResult UVehicleImportService::ImportSource(const FVehicleImportSettings& Settings)
{
    FVehicleImportResult Result;
    const FVehicleImportAnalysis Analysis = AnalyzeSource(Settings);
    Result.bAnalysisSucceeded = Analysis.bCanImport;
    Result.Warnings = Analysis.Warnings;
    Result.Errors = Analysis.Errors;
    if (!Analysis.bCanImport)
    {
        return Result;
    }
    if (Analysis.Format == TEXT("KN5"))
    {
        Result.Errors.Add(TEXT("KN5 requires the dedicated converter and Unreal import adapter; it is not passed to a generic AssetTools factory."));
        return Result;
    }
    if (Settings.DestinationFolder.IsEmpty() || !Settings.DestinationFolder.StartsWith(TEXT("/Game/")))
    {
        Result.Errors.Add(TEXT("DestinationFolder must be a valid Unreal content path beginning with /Game/."));
        return Result;
    }

    if (!FModuleManager::Get().IsModuleLoaded(TEXT("AssetTools")))
    {
        Result.Errors.Add(TEXT("Unreal AssetTools subsystem is unavailable."));
        return Result;
    }

    TArray<FString> SourceFiles;
    SourceFiles.Add(Analysis.NormalizedSourceFile);
    const TArray<UObject*> ImportedObjects = FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get().ImportAssets(SourceFiles, Settings.DestinationFolder, nullptr, true);
    for (UObject* ImportedObject : ImportedObjects)
    {
        if (ImportedObject)
        {
            Result.ImportedAssetPaths.Add(ImportedObject->GetPathName());
        }
    }
    Result.ImportedAssetCount = Result.ImportedAssetPaths.Num();
    Result.bAssetsCreated = Result.ImportedAssetCount > 0;
    if (!Result.bAssetsCreated)
    {
        Result.Errors.Add(FString::Printf(TEXT("Unreal import produced no assets for %s."), *Analysis.NormalizedSourceFile));
    }
    return Result;
}

FVehicleImportResult UVehicleImportService::ImportSourceToVehicle(UVehicleDataAsset* VehicleAsset, const FVehicleImportSettings& Settings)
{
    FVehicleImportResult Result;
    if (!VehicleAsset)
    {
        Result.Errors.Add(TEXT("VehicleAsset is null; imported assets were not associated."));
        return Result;
    }

    const FVehicleImportAnalysis Analysis = AnalyzeSource(Settings);
    Result.bAnalysisSucceeded = Analysis.bCanImport;
    Result.Warnings = Analysis.Warnings;
    Result.Errors = Analysis.Errors;
    if (!Analysis.bCanImport) return Result;

    if (Analysis.Format == TEXT("KN5"))
    {
        FString PartError;
        const int32 AddedParts = CreatePartsFromKn5(VehicleAsset, Analysis.NormalizedSourceFile, Settings.bIncludeInactiveKn5Nodes, PartError);
        if (AddedParts <= 0)
        {
            Result.Errors.Add(PartError.IsEmpty() ? TEXT("KN5 contained no renderable parts.") : PartError);
            return Result;
        }
        Result.ImportedAssetCount = AddedParts;
        Result.bAssetsCreated = true;
        RecordImport(VehicleAsset, Settings, Analysis);
        return Result;
    }

    const FVehicleImportResult ImportResult = ImportSource(Settings);
    Result = ImportResult;
    if (!Result.bAssetsCreated) return Result;

    TArray<UObject*> ImportedAssets;
    for (const FString& AssetPath : Result.ImportedAssetPaths)
    {
        if (UObject* ImportedAsset = LoadObject<UObject>(nullptr, *AssetPath))
        {
            ImportedAssets.Add(ImportedAsset);
        }
    }
    if (ImportedAssets.Num() == 0)
    {
        Result.bAssetsCreated = false;
        Result.Errors.Add(TEXT("Imported assets could not be loaded for vehicle-part association."));
        return Result;
    }

    VehicleAsset->Modify();
    for (UObject* ImportedAsset : ImportedAssets)
    {
        FVehiclePartData Part;
        Part.PartId = MakeUniquePartId(VehicleAsset, ImportedAsset->GetName());
        Part.Category = FName(TEXT("ImportedAsset"));
        Part.Asset = ImportedAsset;
        VehicleAsset->Parts.Add(MoveTemp(Part));
    }
    VehicleAsset->MarkPackageDirty();
    RecordImport(VehicleAsset, Settings, Analysis);
    return Result;
}

TArray<FVehicleImportResult> UVehicleImportService::ImportSourcesToVehicle(UVehicleDataAsset* VehicleAsset, const TArray<FVehicleImportSettings>& Settings)
{
    TArray<FVehicleImportResult> Results;
    Results.Reserve(Settings.Num());
    for (const FVehicleImportSettings& Item : Settings)
    {
        Results.Add(ImportSourceToVehicle(VehicleAsset, Item));
    }
    return Results;
}

int32 UVehicleImportService::CreatePartsFromKn5(UVehicleDataAsset* VehicleAsset, const FString& SourceFile, bool bIncludeInactive, FString& OutError)
{
    OutError.Reset();
    if (!VehicleAsset) { OutError = TEXT("VehicleAsset is null."); return 0; }
    if (SourceFile.IsEmpty() || !FPaths::FileExists(SourceFile)) { OutError = TEXT("KN5 source file does not exist."); return 0; }
    FKn5Document Document;
    FKn5ReadReport Report;
    if (!FKn5Reader::ReadFile(FPaths::ConvertRelativePathToFull(SourceFile), Document, Report, false))
    {
        OutError = FString::Join(Report.Errors, TEXT("; "));
        return 0;
    }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleImport", "CreateKn5Parts", "Create vehicle parts from KN5 hierarchy"));
    VehicleAsset->Modify();
    const int32 Added = AppendKn5Parts(VehicleAsset, Document.Root, NAME_None, bIncludeInactive);
    VehicleAsset->MarkPackageDirty();
    return Added;
}

bool UVehicleImportService::RecordImport(UVehicleDataAsset* VehicleAsset, const FVehicleImportSettings& Settings, const FVehicleImportAnalysis& Analysis)
{
    if (!VehicleAsset || Settings.SourceFile.IsEmpty())
    {
        return false;
    }

    FVehicleImportRecord Record;
    Record.SourceFile = Analysis.NormalizedSourceFile;
    Record.Format = Analysis.Format;
    Record.bConversionSucceeded = Analysis.bCanImport;
    Record.Warnings = Analysis.Warnings;
    Record.Warnings.Append(Analysis.Errors);
    VehicleAsset->Modify();
    VehicleAsset->ImportHistory.Add(MoveTemp(Record));
    VehicleAsset->MarkPackageDirty();
    return true;
}
