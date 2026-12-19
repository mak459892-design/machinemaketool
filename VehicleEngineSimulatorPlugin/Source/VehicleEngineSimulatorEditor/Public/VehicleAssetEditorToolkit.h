#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "VehicleDataTypes.h"

class IDetailsView;
class FVehicleAssetTypeActions;
class SVehiclePreviewViewport;
class SEditableTextBox;

class FVehicleAssetEditorToolkit : public FAssetEditorToolkit, public FGCObject
{
public:
    void Initialize(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& InitToolkitHost, UVehicleDataAsset* InAsset);

    virtual FName GetToolkitFName() const override { return TEXT("VehicleAssetEditor"); }
    virtual FText GetBaseToolkitName() const override { return NSLOCTEXT("VehicleEditor", "AppLabel", "Vehicle Authoring"); }
    virtual FString GetWorldCentricTabPrefix() const override { return TEXT("Vehicle"); }
    virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.15f, 0.35f, 0.75f); }
    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
    virtual FString GetReferencerName() const override { return TEXT("FVehicleAssetEditorToolkit"); }
    virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& TabManager) override;
    virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& TabManager) override;

private:
    TSharedRef<SDockTab> SpawnMainTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> SpawnDetailsTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> SpawnValidationTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> SpawnPartsTab(const FSpawnTabArgs& Args);
    void BuildPartItems();
    void HandlePartSelection(TSharedPtr<FName> Item, ESelectInfo::Type SelectInfo);
    void HandlePartSearchChanged(const FText& SearchText);
    FReply ToggleSelectedPartVisibility();
    FReply ToggleSelectedPartsVisibility();
    FReply DuplicateSelectedPart();
    FReply RemoveSelectedPart();
    FReply AddPartFromForm();
    FReply RenameSelectedPart();
    FReply ReparentSelectedPart();
    TOptional<float> GetSelectedTransformValue(int32 ComponentIndex) const;
    void SetSelectedTransformValue(int32 ComponentIndex, float Value);

private:
    UVehicleDataAsset* EditingAsset = nullptr;
    TSharedPtr<IDetailsView> DetailsView;
    TSharedPtr<SVehiclePreviewViewport> PreviewViewport;
    TArray<TSharedPtr<FName>> PartItems;
    TSharedPtr<class STreeView<TSharedPtr<FName>>> PartTree;
    TSharedPtr<SEditableTextBox> PartIdInput;
    TSharedPtr<SEditableTextBox> ParentIdInput;
    TSharedPtr<SEditableTextBox> CategoryInput;
    FName SelectedPartId = NAME_None;
    FText PartSearchText;
    TSet<FName> SelectedPartIds;
};
