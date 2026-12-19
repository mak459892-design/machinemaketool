#include "VehiclePartEditingService.h"
#include "ScopedTransaction.h"

namespace
{
    int32 FindPart(const UVehicleDataAsset* Asset, FName PartId)
    {
        if (!Asset || PartId.IsNone()) return INDEX_NONE;
        for (int32 Index = 0; Index < Asset->Parts.Num(); ++Index)
        {
            if (Asset->Parts[Index].PartId == PartId) return Index;
        }
        return INDEX_NONE;
    }

    bool ParentExistsOrRoot(const UVehicleDataAsset* Asset, FName ParentId)
    {
        return ParentId.IsNone() || FindPart(Asset, ParentId) != INDEX_NONE;
    }

    FTransform GetWorldTransform(const UVehicleDataAsset* Asset, int32 PartIndex, int32 Depth = 0)
    {
        if (!Asset || !Asset->Parts.IsValidIndex(PartIndex) || Depth > Asset->Parts.Num()) return FTransform::Identity;
        const FVehiclePartData& Part = Asset->Parts[PartIndex];
        const int32 ParentIndex = FindPart(Asset, Part.ParentPartId);
        return ParentIndex == INDEX_NONE ? Part.LocalTransform : Part.LocalTransform * GetWorldTransform(Asset, ParentIndex, Depth + 1);
    }

    bool WouldCreateCycle(const UVehicleDataAsset* Asset, FName PartId, FName NewParentId)
    {
        FName Current = NewParentId;
        for (int32 Depth = 0; Depth <= (Asset ? Asset->Parts.Num() : 0); ++Depth)
        {
            if (Current.IsNone()) return false;
            if (Current == PartId) return true;
            const int32 Index = FindPart(Asset, Current);
            if (Index == INDEX_NONE) return false;
            Current = Asset->Parts[Index].ParentPartId;
        }
        return true;
    }

    bool BeginEdit(UVehicleDataAsset* Asset, FName PartId, FString& OutError)
    {
        if (!Asset) { OutError = TEXT("Vehicle asset is null."); return false; }
        if (PartId.IsNone()) { OutError = TEXT("PartId must not be None."); return false; }
        return true;
    }
}

bool UVehiclePartEditingService::AddPart(UVehicleDataAsset* VehicleAsset, FName PartId, FName ParentPartId, FName Category, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, PartId, OutError) || FindPart(VehicleAsset, PartId) != INDEX_NONE)
    {
        if (OutError.IsEmpty()) OutError = TEXT("PartId already exists.");
        return false;
    }
    if (!ParentExistsOrRoot(VehicleAsset, ParentPartId)) { OutError = TEXT("Parent part does not exist."); return false; }
    if (WouldCreateCycle(VehicleAsset, PartId, ParentPartId)) { OutError = TEXT("Parent relationship would create a cycle."); return false; }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "AddPart", "Add vehicle part"));
    VehicleAsset->Modify();
    FVehiclePartData Part;
    Part.PartId = PartId;
    Part.ParentPartId = ParentPartId;
    Part.Category = Category.IsNone() ? FName(TEXT("Other")) : Category;
    VehicleAsset->Parts.Add(Part);
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::RemovePart(UVehicleDataAsset* VehicleAsset, FName PartId, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, PartId, OutError)) return false;
    const int32 Index = FindPart(VehicleAsset, PartId);
    if (Index == INDEX_NONE) { OutError = TEXT("Part was not found."); return false; }
    const FName NewParent = VehicleAsset->Parts[Index].ParentPartId;
    TArray<TPair<FName, FTransform>> ChildWorldTransforms;
    for (const FVehiclePartData& Part : VehicleAsset->Parts)
    {
        if (Part.ParentPartId == PartId)
        {
            const int32 ChildIndex = FindPart(VehicleAsset, Part.PartId);
            ChildWorldTransforms.Add(TPair<FName, FTransform>(Part.PartId, GetWorldTransform(VehicleAsset, ChildIndex)));
        }
    }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "RemovePart", "Remove vehicle part"));
    VehicleAsset->Modify();
    VehicleAsset->Parts.RemoveAt(Index);
    const int32 NewParentIndex = FindPart(VehicleAsset, NewParent);
    const FTransform NewParentWorld = NewParentIndex == INDEX_NONE ? FTransform::Identity : GetWorldTransform(VehicleAsset, NewParentIndex);
    for (TPair<FName, FTransform>& Child : ChildWorldTransforms)
    {
        const int32 ChildIndex = FindPart(VehicleAsset, Child.Key);
        if (ChildIndex != INDEX_NONE)
        {
            VehicleAsset->Parts[ChildIndex].ParentPartId = NewParent;
            VehicleAsset->Parts[ChildIndex].LocalTransform = Child.Value.GetRelativeTransform(NewParentWorld);
        }
    }
    for (FVehicleDamageDefinition& Damage : VehicleAsset->DamageDefinitions)
    {
        if (Damage.PartId == PartId) Damage.PartId = NAME_None;
    }
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::DuplicatePart(UVehicleDataAsset* VehicleAsset, FName SourcePartId, FName NewPartId, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, SourcePartId, OutError)) return false;
    const int32 SourceIndex = FindPart(VehicleAsset, SourcePartId);
    if (SourceIndex == INDEX_NONE) { OutError = TEXT("Source part was not found."); return false; }
    if (NewPartId.IsNone() || FindPart(VehicleAsset, NewPartId) != INDEX_NONE) { OutError = TEXT("New PartId is invalid or already exists."); return false; }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "DuplicatePart", "Duplicate vehicle part"));
    VehicleAsset->Modify();
    FVehiclePartData Copy = VehicleAsset->Parts[SourceIndex];
    Copy.PartId = NewPartId;
    VehicleAsset->Parts.Add(Copy);
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::RenamePart(UVehicleDataAsset* VehicleAsset, FName OldPartId, FName NewPartId, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, OldPartId, OutError)) return false;
    const int32 Index = FindPart(VehicleAsset, OldPartId);
    if (Index == INDEX_NONE) { OutError = TEXT("Part was not found."); return false; }
    if (NewPartId.IsNone() || FindPart(VehicleAsset, NewPartId) != INDEX_NONE) { OutError = TEXT("New PartId is invalid or already exists."); return false; }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "RenamePart", "Rename vehicle part"));
    VehicleAsset->Modify();
    VehicleAsset->Parts[Index].PartId = NewPartId;
    for (FVehiclePartData& Part : VehicleAsset->Parts) if (Part.ParentPartId == OldPartId) Part.ParentPartId = NewPartId;
    for (FVehicleDamageDefinition& Damage : VehicleAsset->DamageDefinitions) if (Damage.PartId == OldPartId) Damage.PartId = NewPartId;
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::SetParent(UVehicleDataAsset* VehicleAsset, FName PartId, FName NewParentPartId, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, PartId, OutError)) return false;
    const int32 PartIndex = FindPart(VehicleAsset, PartId);
    if (PartIndex == INDEX_NONE) { OutError = TEXT("Part was not found."); return false; }
    if (!ParentExistsOrRoot(VehicleAsset, NewParentPartId)) { OutError = TEXT("New parent part does not exist."); return false; }
    if (WouldCreateCycle(VehicleAsset, PartId, NewParentPartId)) { OutError = TEXT("Parent relationship would create a cycle."); return false; }
    const FTransform WorldTransform = GetWorldTransform(VehicleAsset, PartIndex);
    const int32 ParentIndex = FindPart(VehicleAsset, NewParentPartId);
    const FTransform ParentWorld = ParentIndex == INDEX_NONE ? FTransform::Identity : GetWorldTransform(VehicleAsset, ParentIndex);
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "SetParent", "Change vehicle part parent"));
    VehicleAsset->Modify();
    VehicleAsset->Parts[PartIndex].ParentPartId = NewParentPartId;
    VehicleAsset->Parts[PartIndex].LocalTransform = WorldTransform.GetRelativeTransform(ParentWorld);
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::SetVisibility(UVehicleDataAsset* VehicleAsset, FName PartId, bool bVisible, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, PartId, OutError)) return false;
    const int32 Index = FindPart(VehicleAsset, PartId);
    if (Index == INDEX_NONE) { OutError = TEXT("Part was not found."); return false; }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "SetVisibility", "Change vehicle part visibility"));
    VehicleAsset->Modify();
    VehicleAsset->Parts[Index].bVisible = bVisible;
    VehicleAsset->MarkPackageDirty();
    return true;
}

bool UVehiclePartEditingService::SetTransform(UVehicleDataAsset* VehicleAsset, FName PartId, const FTransform& LocalTransform, FString& OutError)
{
    OutError.Reset();
    if (!BeginEdit(VehicleAsset, PartId, OutError)) return false;
    const int32 Index = FindPart(VehicleAsset, PartId);
    if (Index == INDEX_NONE) { OutError = TEXT("Part was not found."); return false; }
    if (!LocalTransform.IsValid() || LocalTransform.GetLocation().ContainsNaN() || LocalTransform.GetScale3D().ContainsNaN())
    {
        OutError = TEXT("LocalTransform contains invalid values.");
        return false;
    }
    const FScopedTransaction Transaction(NSLOCTEXT("VehicleParts", "SetTransform", "Edit vehicle part transform"));
    VehicleAsset->Modify();
    VehicleAsset->Parts[Index].LocalTransform = LocalTransform;
    VehicleAsset->MarkPackageDirty();
    return true;
}
