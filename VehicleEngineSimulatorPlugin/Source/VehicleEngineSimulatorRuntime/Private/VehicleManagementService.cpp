#include "VehicleManagementService.h"

#include "UObject/UObjectGlobals.h"

namespace
{
    bool ContainsIgnoreCase(const FString& Value, const FString& Search)
    {
        return Search.IsEmpty() || Value.Contains(Search, ESearchCase::IgnoreCase);
    }

    bool HasAllTags(const TArray<FString>& ActualTags, const TArray<FString>& RequiredTags)
    {
        for (const FString& Required : RequiredTags)
        {
            bool bFound = false;
            for (const FString& Actual : ActualTags)
            {
                if (Actual.Equals(Required, ESearchCase::IgnoreCase))
                {
                    bFound = true;
                    break;
                }
            }
            if (!bFound)
            {
                return false;
            }
        }
        return true;
    }
}

TArray<FVehicleDatabaseEntry> UVehicleManagementService::SearchDatabase(const UVehicleDatabaseAsset* Database, const FVehicleDatabaseQuery& Query)
{
    TArray<FVehicleDatabaseEntry> Results;
    if (!Database)
    {
        return Results;
    }
    for (const FVehicleDatabaseEntry& Entry : Database->Vehicles)
    {
        const bool bTextMatch = ContainsIgnoreCase(Entry.VehicleId.ToString(), Query.Text) || ContainsIgnoreCase(Entry.DisplayName.ToString(), Query.Text);
        const bool bManufacturerMatch = ContainsIgnoreCase(Entry.Manufacturer, Query.Manufacturer);
        const bool bYearMatch = Query.ModelYear <= 0 || Entry.ModelYear == Query.ModelYear;
        if (bTextMatch && bManufacturerMatch && bYearMatch && HasAllTags(Entry.Tags, Query.RequiredTags))
        {
            Results.Add(Entry);
        }
    }
    return Results;
}

bool UVehicleManagementService::ValidateDependencies(const UVehicleDataAsset* VehicleAsset, TArray<FVehicleDependencyIssue>& OutIssues)
{
    OutIssues.Reset();
    if (!VehicleAsset)
    {
        FVehicleDependencyIssue Issue;
        Issue.Subject = TEXT("VehicleAsset");
        Issue.Message = TEXT("Vehicle asset is null.");
        Issue.bIsError = true;
        OutIssues.Add(Issue);
        return false;
    }

    auto AddIssue = [&OutIssues](const FString& Subject, const FString& Message, bool bIsError)
    {
        FVehicleDependencyIssue Issue;
        Issue.Subject = Subject;
        Issue.Message = Message;
        Issue.bIsError = bIsError;
        OutIssues.Add(Issue);
    };

    TSet<FName> PartIds;
    for (const FVehiclePartData& Part : VehicleAsset->Parts)
    {
        if (Part.PartId.IsNone())
        {
            AddIssue(TEXT("Part"), TEXT("Part has no PartId."), true);
            continue;
        }
        if (PartIds.Contains(Part.PartId))
        {
            AddIssue(Part.PartId.ToString(), TEXT("Duplicate PartId."), true);
        }
        PartIds.Add(Part.PartId);
        if (!Part.ParentPartId.IsNone() && !PartIds.Contains(Part.ParentPartId))
        {
            FVehicleDependencyIssue Issue;
            Issue.Subject = Part.PartId.ToString();
            Issue.Message = FString::Printf(TEXT("Parent part %s is not present before this part."), *Part.ParentPartId.ToString());
            Issue.bIsError = true;
            OutIssues.Add(Issue);
        }
        if (!Part.Asset)
        {
            FVehicleDependencyIssue Issue;
            Issue.Subject = Part.PartId.ToString();
            Issue.Message = TEXT("Part has no referenced Unreal Asset; this is a warning until import is complete.");
            Issue.bIsError = false;
            OutIssues.Add(Issue);
        }
    }
    for (const FVehicleDamageDefinition& Damage : VehicleAsset->DamageDefinitions)
    {
        if (!Damage.PartId.IsNone() && !PartIds.Contains(Damage.PartId))
        {
            AddIssue(Damage.PartId.ToString(), TEXT("Damage definition references a missing part."), true);
        }
    }
    TSet<FName> PresetIds;
    for (const FVehiclePresetReference& Preset : VehicleAsset->Presets)
    {
        if (Preset.PresetId.IsNone() || PresetIds.Contains(Preset.PresetId))
        {
            AddIssue(Preset.PresetId.ToString(), TEXT("Preset ID is missing or duplicated."), true);
        }
        PresetIds.Add(Preset.PresetId);
        if (Preset.SourceAssetPath.IsEmpty())
        {
            AddIssue(Preset.PresetId.ToString(), TEXT("Preset has no source asset path; it cannot be applied automatically."), false);
        }
    }
    return !OutIssues.ContainsByPredicate([](const FVehicleDependencyIssue& Issue) { return Issue.bIsError; });
}

FVehiclePresetApplicationPlan UVehicleManagementService::BuildPresetApplicationPlan(const UVehicleDataAsset* VehicleAsset, FName PresetId)
{
    FVehiclePresetApplicationPlan Plan;
    Plan.PresetId = PresetId;
    if (!VehicleAsset)
    {
        Plan.Warnings.Add(TEXT("Vehicle asset is null."));
        return Plan;
    }
    for (const FVehiclePresetReference& Preset : VehicleAsset->Presets)
    {
        if (Preset.PresetId == PresetId)
        {
            Plan.SourceAssetPath = Preset.SourceAssetPath;
            Plan.bCanApply = !Preset.SourceAssetPath.IsEmpty();
            if (!Plan.bCanApply)
            {
                Plan.Warnings.Add(TEXT("Preset source asset path is empty; no data was changed."));
            }
            return Plan;
        }
    }
    Plan.Warnings.Add(TEXT("Preset ID was not found; no data was changed."));
    return Plan;
}

TArray<FVehicleTuningDiffEntry> UVehicleManagementService::BuildTuningDiff(const FVehicleTuningVariant& Variant)
{
    TArray<FVehicleTuningDiffEntry> Results;
    auto Add = [&Results](const TCHAR* Name, float Value)
    {
        FVehicleTuningDiffEntry Entry;
        Entry.PropertyName = Name;
        Entry.BeforeValue = 1.0f;
        Entry.AfterValue = Value;
        Results.Add(Entry);
    };
    Add(TEXT("EnginePowerMultiplier"), Variant.EnginePowerMultiplier);
    Add(TEXT("FinalDriveMultiplier"), Variant.FinalDriveMultiplier);
    Add(TEXT("SuspensionRateMultiplier"), Variant.SuspensionRateMultiplier);
    Add(TEXT("TireGripMultiplier"), Variant.TireGripMultiplier);
    return Results;
}

FVehicleDamageRuntimeState UVehicleManagementService::EvaluateDamage(const UVehicleDataAsset* VehicleAsset, FName PartId, float DamageAmount)
{
    FVehicleDamageRuntimeState Result;
    Result.PartId = PartId;
    if (!VehicleAsset)
    {
        return Result;
    }
    for (const FVehicleDamageDefinition& Definition : VehicleAsset->DamageDefinitions)
    {
        if (Definition.PartId == PartId)
        {
            Result.RemainingDurability = FMath::Max(0.0f, Definition.Durability - FMath::Max(0.0f, DamageAmount));
            Result.bFailed = Result.RemainingDurability <= FMath::Max(0.0f, Definition.FailureThreshold);
            Result.bShouldDetach = Result.bFailed && Definition.bDetachOnFailure;
            Result.DamagedMaterialPath = Definition.DamagedMaterialPath;
            return Result;
        }
    }
    return Result;
}

UVehicleDataAsset* UVehicleManagementService::DuplicateVehicleAsset(const UVehicleDataAsset* Source, UObject* Outer, FName NewName)
{
    if (!Source || !Outer || NewName.IsNone())
    {
        return nullptr;
    }
    UVehicleDataAsset* Duplicate = DuplicateObject<UVehicleDataAsset>(Source, Outer, NewName);
    if (Duplicate)
    {
        Duplicate->MarkPackageDirty();
    }
    return Duplicate;
}
