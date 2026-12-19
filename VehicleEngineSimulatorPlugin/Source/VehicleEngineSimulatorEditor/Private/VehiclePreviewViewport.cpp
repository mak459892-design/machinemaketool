#include "VehiclePreviewViewport.h"

#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "VehicleDataTypes.h"

void SVehiclePreviewViewport::Construct(const FArguments& InArgs)
{
    VehicleAsset = InArgs._VehicleAsset;
    SEditorViewport::Construct(SEditorViewport::FArguments());
    RefreshPreview();
}

SVehiclePreviewViewport::~SVehiclePreviewViewport()
{
    ClearPreviewComponents();
}

TSharedRef<FEditorViewportClient> SVehiclePreviewViewport::MakeEditorViewportClient()
{
    ViewportClient = MakeShared<FEditorViewportClient>(nullptr, &PreviewScene, SharedThis(this));
    ViewportClient->SetRealtime(true);
    ViewportClient->SetViewLocation(FVector(350.0f, -350.0f, 180.0f));
    ViewportClient->SetViewRotation(FRotator(-15.0f, 40.0f, 0.0f));
    ViewportClient->SetViewMode(VMI_Lit);
    return ViewportClient.ToSharedRef();
}

void SVehiclePreviewViewport::ClearPreviewComponents()
{
    for (UActorComponent* Component : PreviewComponents)
    {
        if (Component)
        {
            PreviewScene.RemoveComponent(Component);
            Component->DestroyComponent();
        }
    }
    PreviewComponents.Reset();
}

FTransform SVehiclePreviewViewport::GetWorldTransformForPart(int32 PartIndex) const
{
    if (!VehicleAsset || !VehicleAsset->Parts.IsValidIndex(PartIndex))
    {
        return FTransform::Identity;
    }

    FTransform Result = VehicleAsset->Parts[PartIndex].LocalTransform;
    TSet<int32> Visited;
    int32 CurrentIndex = PartIndex;
    while (VehicleAsset->Parts.IsValidIndex(CurrentIndex) && !Visited.Contains(CurrentIndex))
    {
        Visited.Add(CurrentIndex);
        const FName ParentId = VehicleAsset->Parts[CurrentIndex].ParentPartId;
        if (ParentId == NAME_None)
        {
            break;
        }

        int32 ParentIndex = INDEX_NONE;
        for (int32 Index = 0; Index < VehicleAsset->Parts.Num(); ++Index)
        {
            if (VehicleAsset->Parts[Index].PartId == ParentId)
            {
                ParentIndex = Index;
                break;
            }
        }
        if (ParentIndex == INDEX_NONE || Visited.Contains(ParentIndex))
        {
            break;
        }
        Result = Result * VehicleAsset->Parts[ParentIndex].LocalTransform;
        CurrentIndex = ParentIndex;
    }
    return Result;
}

void SVehiclePreviewViewport::RefreshPreview()
{
    ClearPreviewComponents();
    if (!VehicleAsset)
    {
        return;
    }

    for (int32 PartIndex = 0; PartIndex < VehicleAsset->Parts.Num(); ++PartIndex)
    {
        const FVehiclePartData& Part = VehicleAsset->Parts[PartIndex];
        if (!Part.Asset)
        {
            continue;
        }

        UActorComponent* Component = nullptr;
        if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(Part.Asset))
        {
            UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(GetTransientPackage());
            MeshComponent->SetStaticMesh(StaticMesh);
            Component = MeshComponent;
        }
        else if (USkeletalMesh* SkeletalMesh = Cast<USkeletalMesh>(Part.Asset))
        {
            USkeletalMeshComponent* MeshComponent = NewObject<USkeletalMeshComponent>(GetTransientPackage());
            MeshComponent->SetSkeletalMesh(SkeletalMesh);
            Component = MeshComponent;
        }

        if (!Component)
        {
            continue;
        }

        if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
        {
            SceneComponent->SetVisibility(Part.bVisible, true);
            SceneComponent->SetComponentTransform(GetWorldTransformForPart(PartIndex));
        }
        if (UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(Component))
        {
            PrimitiveComponent->SetRenderCustomDepth(SelectedParts.Contains(Part.PartId));
            PrimitiveComponent->CustomDepthStencilValue = SelectedParts.Contains(Part.PartId) ? 1 : 0;
        }
        PreviewScene.AddComponent(Component, GetWorldTransformForPart(PartIndex));
        PreviewComponents.Add(Component);
    }
    FocusVehicle();
}

void SVehiclePreviewViewport::FocusVehicle()
{
    if (ViewportClient.IsValid())
    {
        ViewportClient->SetViewLocation(FVector(350.0f, -350.0f, 180.0f));
        ViewportClient->SetViewRotation(FRotator(-15.0f, 40.0f, 0.0f));
        ViewportClient->Invalidate();
    }
}

void SVehiclePreviewViewport::ToggleWireframe()
{
    bWireframe = !bWireframe;
    if (ViewportClient.IsValid())
    {
        ViewportClient->SetViewMode(bWireframe ? VMI_Wireframe : VMI_Lit);
        ViewportClient->Invalidate();
    }
}

void SVehiclePreviewViewport::ToggleCollision()
{
    bShowCollision = !bShowCollision;
    if (ViewportClient.IsValid())
    {
        ViewportClient->EngineShowFlags.Collision = bShowCollision;
        ViewportClient->Invalidate();
    }
}

void SVehiclePreviewViewport::SetSelectedParts(const TSet<FName>& InSelectedParts)
{
    SelectedParts = InSelectedParts;
    RefreshPreview();
}
