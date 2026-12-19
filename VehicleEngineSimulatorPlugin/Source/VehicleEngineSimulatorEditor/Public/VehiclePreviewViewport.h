#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"
#include "EditorViewportClient.h"
#include "AdvancedPreviewScene.h"

class UVehicleDataAsset;

class SVehiclePreviewViewport : public SEditorViewport
{
public:
    SLATE_BEGIN_ARGS(SVehiclePreviewViewport) {}
        SLATE_ARGUMENT(UVehicleDataAsset*, VehicleAsset)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    virtual ~SVehiclePreviewViewport() override;

    void RefreshPreview();
    void FocusVehicle();
    void ToggleWireframe();
    void ToggleCollision();
    void SetSelectedParts(const TSet<FName>& InSelectedParts);

protected:
    virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;
    virtual EVisibility OnGetViewportRenderTargetVisibility() const override { return EVisibility::Visible; }

private:
    void ClearPreviewComponents();
    FTransform GetWorldTransformForPart(int32 PartIndex) const;

    UVehicleDataAsset* VehicleAsset = nullptr;
    FPreviewScene PreviewScene;
    TSharedPtr<FEditorViewportClient> ViewportClient;
    TArray<TObjectPtr<UActorComponent>> PreviewComponents;
    bool bWireframe = false;
    bool bShowCollision = false;
    TSet<FName> SelectedParts;
};
