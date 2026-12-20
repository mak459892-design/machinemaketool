#include "VehicleAssetEditorToolkit.h"
#include "EngineSimulatorIntegrationService.h"
#include "VehiclePartEditingService.h"
#include "VehiclePreviewViewport.h"

#include "Editor.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Misc/Paths.h"
#include "PropertyEditorModule.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Views/STreeView.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "VehicleAssetEditorToolkit"

namespace VehicleEditorTabs
{
    static const FName Main(TEXT("VehicleEditor_Main"));
    static const FName Parts(TEXT("VehicleEditor_Parts"));
    static const FName Details(TEXT("VehicleEditor_Details"));
    static const FName Validation(TEXT("VehicleEditor_Validation"));
}

void FVehicleAssetEditorToolkit::Initialize(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& InitToolkitHost, UVehicleDataAsset* InAsset)
{
    EditingAsset = InAsset;
    BuildPartItems();

    FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
    FDetailsViewArgs DetailsArgs;
    DetailsArgs.bUpdatesFromSelection = false;
    DetailsArgs.bLockable = false;
    DetailsArgs.bAllowSearch = true;
    DetailsView = PropertyModule.CreateDetailView(DetailsArgs);
    DetailsView->SetObject(EditingAsset);

    const TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout(TEXT("VehicleAssetEditor_Layout_v1"))
        ->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
            ->Split(FTabManager::NewStack()->AddTab(VehicleEditorTabs::Main, ETabState::OpenedTab)->SetSizeCoefficient(0.62f))
            ->Split(FTabManager::NewStack()->AddTab(VehicleEditorTabs::Parts, ETabState::OpenedTab)->SetSizeCoefficient(0.18f))
            ->Split(FTabManager::NewStack()->AddTab(VehicleEditorTabs::Details, ETabState::OpenedTab)->SetSizeCoefficient(0.20f)))
        ->AddArea(FTabManager::NewArea(400, 180)->Split(FTabManager::NewStack()->AddTab(VehicleEditorTabs::Validation, ETabState::OpenedTab)));

    InitAssetEditor(Mode, InitToolkitHost, GetToolkitFName(), Layout, true, true, EditingAsset);
}

void FVehicleAssetEditorToolkit::AddReferencedObjects(FReferenceCollector& Collector)
{
    Collector.AddReferencedObject(EditingAsset);
}

void FVehicleAssetEditorToolkit::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
    InTabManager->RegisterTabSpawner(VehicleEditorTabs::Main, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnMainTab)).SetDisplayName(LOCTEXT("MainTab", "Vehicle Preview"));
    InTabManager->RegisterTabSpawner(VehicleEditorTabs::Parts, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnPartsTab)).SetDisplayName(LOCTEXT("PartsTab", "Parts"));
    InTabManager->RegisterTabSpawner(VehicleEditorTabs::Details, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnDetailsTab)).SetDisplayName(LOCTEXT("DetailsTab", "Details"));
    InTabManager->RegisterTabSpawner(VehicleEditorTabs::Validation, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnValidationTab)).SetDisplayName(LOCTEXT("ValidationTab", "Validation"));
}

void FVehicleAssetEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    InTabManager->UnregisterTabSpawner(VehicleEditorTabs::Main);
    InTabManager->UnregisterTabSpawner(VehicleEditorTabs::Parts);
    InTabManager->UnregisterTabSpawner(VehicleEditorTabs::Details);
    InTabManager->UnregisterTabSpawner(VehicleEditorTabs::Validation);
    FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
}

TSharedRef<SDockTab> FVehicleAssetEditorToolkit::SpawnMainTab(const FSpawnTabArgs& Args)
{
    PreviewViewport = SNew(SVehiclePreviewViewport).VehicleAsset(EditingAsset);
    return SNew(SDockTab).Label(LOCTEXT("PreviewLabel", "Vehicle Preview"))
        [SNew(SBorder)
            .Padding(16.0f)
            .BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                [SNew(STextBlock).Text(LOCTEXT("PreviewTitle", "3D Vehicle Preview"))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
                    [SNew(SButton).Text(LOCTEXT("Wireframe", "Wireframe")).OnClicked_Lambda([this]() { if (PreviewViewport.IsValid()) PreviewViewport->ToggleWireframe(); return FReply::Handled(); })]
                    + SHorizontalBox::Slot().AutoWidth()
                    [SNew(SButton).Text(LOCTEXT("Collision", "Collision")).OnClicked_Lambda([this]() { if (PreviewViewport.IsValid()) PreviewViewport->ToggleCollision(); return FReply::Handled(); })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("OpenEngineSimulator", "Engine Simulatorで開く")).OnClicked_Lambda([this]()
                    {
                        const FEngineSimulatorExportResult Result = UEngineSimulatorIntegrationService::OpenInEngineSimulator(EditingAsset, FString());
                        if (!Result.bSucceeded) UE_LOG(LogTemp, Error, TEXT("Engine Simulator open failed: %s"), *FString::Join(Result.Errors, TEXT("; ")));
                        return FReply::Handled();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("ExportEngineSimulator", "現在の設定を書き出す")).OnClicked_Lambda([this]()
                    {
                        const FEngineSimulatorExportResult Result = UEngineSimulatorIntegrationService::ExportForReview(EditingAsset, FString(), true);
                        if (!Result.bSucceeded) UE_LOG(LogTemp, Error, TEXT("Engine Simulator export failed: %s"), *FString::Join(Result.Errors, TEXT("; ")));
                        return FReply::Handled();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("ReloadEngineSimulator", "最新設定で再読み込み")).OnClicked_Lambda([this]()
                    {
                        FString Error;
                        if (!UEngineSimulatorIntegrationService::ReloadLatestReview(EditingAsset, Error)) UE_LOG(LogTemp, Error, TEXT("Engine Simulator reload failed: %s"), *Error);
                        return FReply::Handled();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("SaveEngineReview", "確認用ファイルを保存")).OnClicked_Lambda([this]()
                    {
                        const FEngineSimulatorExportResult Result = UEngineSimulatorIntegrationService::SaveReviewCopy(EditingAsset, FPaths::ProjectSavedDir());
                        if (!Result.bSucceeded) UE_LOG(LogTemp, Error, TEXT("Engine Simulator review save failed: %s"), *FString::Join(Result.Errors, TEXT("; ")));
                        return FReply::Handled();
                    })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SButton).Text(LOCTEXT("StopEngineSimulator", "Engine Simulatorの終了")).OnClicked_Lambda([]()
                    {
                        FString Error;
                        if (!UEngineSimulatorIntegrationService::TerminateEngineSimulator(Error)) UE_LOG(LogTemp, Warning, TEXT("Engine Simulator stop: %s"), *Error);
                        return FReply::Handled();
                    })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
                    [SNew(SButton).Text(LOCTEXT("ImportEngineSimulatorCsv", "Engine Simulator計算CSVを取り込む")).OnClicked_Lambda([this]()
                    {
                        TArray<FString> SelectedFiles;
                        const FString DefaultPath = FPaths::ProjectSavedDir();
                        if (FDesktopPlatformModule::Get() && FDesktopPlatformModule::Get()->OpenFileDialog(nullptr, TEXT("Engine Simulator計算結果CSVを選択"), DefaultPath, TEXT(""), TEXT("CSV files (*.csv)|*.csv"), EFileDialogFlags::None, SelectedFiles) && SelectedFiles.Num() > 0)
                        {
                            FString Error;
                            if (!UEngineSimulatorIntegrationService::ImportEngineSimulatorResultCsv(EditingAsset, SelectedFiles[0], Error))
                                UE_LOG(LogTemp, Error, TEXT("Engine Simulator CSV import failed: %s"), *Error);
                        }
                        return FReply::Handled();
                    })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
                    [SNew(SButton).Text(LOCTEXT("AutoImportEngineSimulatorResult", "最新のEngine Simulator計算結果を自動取込")).OnClicked_Lambda([this]()
                    {
                        FString Error;
                        if (!UEngineSimulatorIntegrationService::ImportLatestEngineSimulatorResult(EditingAsset, FString(), Error))
                            UE_LOG(LogTemp, Warning, TEXT("Engine Simulator automatic result import: %s"), *Error);
                        return FReply::Handled();
                    })]
                    + SHorizontalBox::Slot().AutoWidth()
                    [SNew(SButton).Text(LOCTEXT("ImportEngineSimulatorAudio", "Engine Simulator WAVをSoundWave化")).OnClicked_Lambda([this]()
                    {
                        const FEngineSimulatorAudioImportResult Result = UEngineSimulatorIntegrationService::ImportEngineSimulatorAudioAssets(EditingAsset, TEXT("/Game/EngineSimulatorAudio"));
                        if (!Result.bSucceeded)
                            UE_LOG(LogTemp, Warning, TEXT("Engine Simulator audio import: %s"), *FString::Join(Result.Errors, TEXT("; ")));
                        return FReply::Handled();
                    })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 4)
                [SNew(STextBlock).Text_Lambda([this]()
                {
                    const FEngineSimulatorRuntimeStatus Status = UEngineSimulatorIntegrationService::GetRuntimeStatus(EditingAsset);
                    const FString ResultPath = EditingAsset ? EditingAsset->EngineSimulatorResultImportPath : FString();
                    return FText::FromString(FString::Printf(TEXT("Engine Simulator: %s | Sync: %s | Script: %s | Result CSV: %s"), Status.bRunning ? TEXT("Running") : TEXT("Stopped"), *Status.SyncState, *Status.LoadedEngineScript, *ResultPath));
                })]
                + SVerticalBox::Slot().FillHeight(1.0f)
                [PreviewViewport.ToSharedRef()]]];
}

TSharedRef<SDockTab> FVehicleAssetEditorToolkit::SpawnDetailsTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).Label(LOCTEXT("DetailsLabel", "Details"))[DetailsView.ToSharedRef()];
}

TSharedRef<SDockTab> FVehicleAssetEditorToolkit::SpawnValidationTab(const FSpawnTabArgs& Args)
{
    const int32 PartCount = EditingAsset ? EditingAsset->Parts.Num() : 0;
    const int32 FuelTankCount = EditingAsset ? EditingAsset->FuelTanks.Num() : 0;
    const FText Summary = FText::Format(LOCTEXT("ValidationSummary", "Asset structure check\n\nParts: {0}\nFuel tanks: {1}\nEngine output points: {2}\n\nNo destructive changes are made by this panel. Detailed validation rules will be added with Phase 9."), PartCount, FuelTankCount, EditingAsset ? EditingAsset->EngineOutputCurve.Num() : 0);
    return SNew(SDockTab).Label(LOCTEXT("ValidationLabel", "Validation"))[SNew(SScrollBox)+SScrollBox::Slot()[SNew(STextBlock).Text(Summary)]];
}

TSharedRef<SDockTab> FVehicleAssetEditorToolkit::SpawnPartsTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).Label(LOCTEXT("PartsLabel", "Parts"))
        [SNew(SBorder).Padding(6.0f)
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
                [SNew(SSearchBox).HintText(LOCTEXT("PartSearchHint", "Search parts")).OnTextChanged(this, &FVehicleAssetEditorToolkit::HandlePartSearchChanged)]
                + SVerticalBox::Slot().FillHeight(1.0f)
                [SAssignNew(PartTree, STreeView<TSharedPtr<FName>>)
                    .TreeItemsSource(&PartItems)
                    .SelectionMode(ESelectionMode::Multi)
                    .OnSelectionChanged(this, &FVehicleAssetEditorToolkit::HandlePartSelection)
                    .OnGenerateRow_Lambda([this](TSharedPtr<FName> Item, const TSharedRef<STableViewBase>& OwnerTable)
                    {
                        FString Label = TEXT("<unnamed>");
                        if (Item.IsValid() && EditingAsset)
                        {
                            for (const FVehiclePartData& Part : EditingAsset->Parts)
                            {
                                if (Part.PartId == *Item)
                                {
                                    Label = FString::Printf(TEXT("%s  [%s]  %.2f kg%s"), *Part.PartId.ToString(), *Part.Category.ToString(), Part.MassKg, Part.bVisible ? TEXT("") : TEXT("  [Hidden]"));
                                    break;
                                }
                            }
                        }
                        return SNew(STableRow<TSharedPtr<FName>>, OwnerTable)[SNew(STextBlock).Text(FText::FromString(Label))];
                    })
                    .OnGetChildren_Lambda([](TSharedPtr<FName>, TArray<TSharedPtr<FName>>& OutChildren) {})]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("ToggleVisibility", "Toggle selected visibility")).OnClicked(this, &FVehicleAssetEditorToolkit::ToggleSelectedPartVisibility)]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SButton).Text(LOCTEXT("ToggleMultiVisibility", "Toggle all selected")).OnClicked(this, &FVehicleAssetEditorToolkit::ToggleSelectedPartsVisibility)]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("DuplicatePart", "Duplicate")).OnClicked(this, &FVehicleAssetEditorToolkit::DuplicateSelectedPart)]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SButton).Text(LOCTEXT("RemovePart", "Remove")).OnClicked(this, &FVehicleAssetEditorToolkit::RemoveSelectedPart)]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
                [SAssignNew(PartIdInput, SEditableTextBox).HintText(LOCTEXT("PartIdHint", "Part ID / new name"))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [SAssignNew(ParentIdInput, SEditableTextBox).HintText(LOCTEXT("ParentIdHint", "Parent Part ID (empty = root)"))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [SAssignNew(CategoryInput, SEditableTextBox).HintText(LOCTEXT("CategoryHint", "Category (for Add)"))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
                [SNew(STextBlock).Text(LOCTEXT("TransformTitle", "Selected Transform (Location / Rotation / Scale)"))]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).LabelVAlign(VAlign_Center).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(0); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(0, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(1); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(1, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(2); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(2, Value); })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(3); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(3, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(4); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(4, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(5); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(5, Value); })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(6); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(6, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 2, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(7); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(7, Value); })]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SNumericEntryBox<float>).AllowSpin(true).Value_Lambda([this]() { return GetSelectedTransformValue(8); }).OnValueCommitted_Lambda([this](float Value, ETextCommit::Type) { SetSelectedTransformValue(8, Value); })]]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 2, 0)
                    [SNew(SButton).Text(LOCTEXT("AddPartFromForm", "Add")).OnClicked(this, &FVehicleAssetEditorToolkit::AddPartFromForm)]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SButton).Text(LOCTEXT("RenamePartFromForm", "Rename selected")).OnClicked(this, &FVehicleAssetEditorToolkit::RenameSelectedPart)]
                    + SHorizontalBox::Slot().FillWidth(1.0f).Padding(2, 0, 0, 0)
                    [SNew(SButton).Text(LOCTEXT("ReparentPartFromForm", "Set parent")).OnClicked(this, &FVehicleAssetEditorToolkit::ReparentSelectedPart)]]]];
}

void FVehicleAssetEditorToolkit::BuildPartItems()
{
    PartItems.Reset();
    if (!EditingAsset) return;
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        if (PartSearchText.IsEmpty() || Part.PartId.ToString().Contains(PartSearchText.ToString(), ESearchCase::IgnoreCase) || Part.Category.ToString().Contains(PartSearchText.ToString(), ESearchCase::IgnoreCase))
        {
            PartItems.Add(MakeShared<FName>(Part.PartId));
        }
    }
}

void FVehicleAssetEditorToolkit::HandlePartSelection(TSharedPtr<FName> Item, ESelectInfo::Type SelectInfo)
{
    SelectedPartId = Item.IsValid() ? *Item : NAME_None;
    SelectedPartIds.Reset();
    if (PartTree.IsValid())
    {
        for (const TSharedPtr<FName>& Selected : PartTree->GetSelectedItems())
        {
            if (Selected.IsValid()) SelectedPartIds.Add(*Selected);
        }
    }
    if (PreviewViewport.IsValid())
    {
        PreviewViewport->SetSelectedParts(SelectedPartIds);
        PreviewViewport->FocusVehicle();
    }
}

void FVehicleAssetEditorToolkit::HandlePartSearchChanged(const FText& SearchText)
{
    PartSearchText = SearchText;
    BuildPartItems();
    if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
}

FReply FVehicleAssetEditorToolkit::ToggleSelectedPartVisibility()
{
    if (!EditingAsset || SelectedPartId == NAME_None)
    {
        return FReply::Handled();
    }

    bool bCurrentVisibility = true;
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        if (Part.PartId == SelectedPartId)
        {
            bCurrentVisibility = Part.bVisible;
            break;
        }
    }
    FString Error;
    if (UVehiclePartEditingService::SetVisibility(EditingAsset, SelectedPartId, !bCurrentVisibility, Error))
    {
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::ToggleSelectedPartsVisibility()
{
    if (!EditingAsset) return FReply::Handled();
    TSet<FName> Targets = SelectedPartIds;
    if (Targets.IsEmpty() && SelectedPartId != NAME_None) Targets.Add(SelectedPartId);
    if (Targets.IsEmpty()) return FReply::Handled();
    bool bAnyVisible = false;
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        if (Targets.Contains(Part.PartId)) bAnyVisible |= Part.bVisible;
    }
    for (const FName& PartId : Targets)
    {
        FString Error;
        UVehiclePartEditingService::SetVisibility(EditingAsset, PartId, !bAnyVisible, Error);
    }
    BuildPartItems();
    if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
    if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::DuplicateSelectedPart()
{
    if (!EditingAsset || SelectedPartId == NAME_None) return FReply::Handled();
    FName NewPartId = FName(*(SelectedPartId.ToString() + TEXT("_Copy")));
    int32 Suffix = 2;
    while (EditingAsset->Parts.ContainsByPredicate([NewPartId](const FVehiclePartData& Part) { return Part.PartId == NewPartId; }))
    {
        NewPartId = FName(*(SelectedPartId.ToString() + FString::Printf(TEXT("_Copy%d"), Suffix++)));
    }
    FString Error;
    if (UVehiclePartEditingService::DuplicatePart(EditingAsset, SelectedPartId, NewPartId, Error))
    {
        SelectedPartId = NewPartId;
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::RemoveSelectedPart()
{
    if (!EditingAsset || SelectedPartId == NAME_None) return FReply::Handled();
    const FName RemovedPartId = SelectedPartId;
    FString Error;
    if (UVehiclePartEditingService::RemovePart(EditingAsset, RemovedPartId, Error))
    {
        SelectedPartId = NAME_None;
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::AddPartFromForm()
{
    if (!EditingAsset || !PartIdInput.IsValid()) return FReply::Handled();
    const FName NewPartId(*PartIdInput->GetText().ToString().TrimStartAndEnd());
    const FName ParentId = ParentIdInput.IsValid() ? FName(*ParentIdInput->GetText().ToString().TrimStartAndEnd()) : NAME_None;
    const FName Category = CategoryInput.IsValid() ? FName(*CategoryInput->GetText().ToString().TrimStartAndEnd()) : FName(TEXT("Other"));
    FString Error;
    if (UVehiclePartEditingService::AddPart(EditingAsset, NewPartId, ParentId, Category, Error))
    {
        SelectedPartId = NewPartId;
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::RenameSelectedPart()
{
    if (!EditingAsset || SelectedPartId == NAME_None || !PartIdInput.IsValid()) return FReply::Handled();
    const FName NewPartId(*PartIdInput->GetText().ToString().TrimStartAndEnd());
    FString Error;
    if (UVehiclePartEditingService::RenamePart(EditingAsset, SelectedPartId, NewPartId, Error))
    {
        SelectedPartId = NewPartId;
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

FReply FVehicleAssetEditorToolkit::ReparentSelectedPart()
{
    if (!EditingAsset || SelectedPartId == NAME_None || !ParentIdInput.IsValid()) return FReply::Handled();
    const FName NewParentId(*ParentIdInput->GetText().ToString().TrimStartAndEnd());
    FString Error;
    if (UVehiclePartEditingService::SetParent(EditingAsset, SelectedPartId, NewParentId, Error))
    {
        BuildPartItems();
        if (PartTree.IsValid()) PartTree->RequestTreeRefresh();
        if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
    }
    return FReply::Handled();
}

TOptional<float> FVehicleAssetEditorToolkit::GetSelectedTransformValue(int32 ComponentIndex) const
{
    if (!EditingAsset || SelectedPartId == NAME_None) return TOptional<float>();
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        if (Part.PartId != SelectedPartId) continue;
        const FVector Location = Part.LocalTransform.GetLocation();
        const FRotator Rotation = Part.LocalTransform.Rotator();
        const FVector Scale = Part.LocalTransform.GetScale3D();
        switch (ComponentIndex)
        {
        case 0: return Location.X;
        case 1: return Location.Y;
        case 2: return Location.Z;
        case 3: return Rotation.Roll;
        case 4: return Rotation.Pitch;
        case 5: return Rotation.Yaw;
        case 6: return Scale.X;
        case 7: return Scale.Y;
        case 8: return Scale.Z;
        default: return TOptional<float>();
        }
    }
    return TOptional<float>();
}

void FVehicleAssetEditorToolkit::SetSelectedTransformValue(int32 ComponentIndex, float Value)
{
    if (!EditingAsset || SelectedPartId == NAME_None || !FMath::IsFinite(Value)) return;
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        if (Part.PartId != SelectedPartId) continue;
        FTransform NewTransform = Part.LocalTransform;
        FVector Location = NewTransform.GetLocation();
        FRotator Rotation = NewTransform.Rotator();
        FVector Scale = NewTransform.GetScale3D();
        switch (ComponentIndex)
        {
        case 0: Location.X = Value; break;
        case 1: Location.Y = Value; break;
        case 2: Location.Z = Value; break;
        case 3: Rotation.Roll = Value; break;
        case 4: Rotation.Pitch = Value; break;
        case 5: Rotation.Yaw = Value; break;
        case 6: Scale.X = Value; break;
        case 7: Scale.Y = Value; break;
        case 8: Scale.Z = Value; break;
        default: return;
        }
        NewTransform.SetLocation(Location);
        NewTransform.SetRotation(Rotation.Quaternion());
        NewTransform.SetScale3D(Scale);
        FString Error;
        if (UVehiclePartEditingService::SetTransform(EditingAsset, SelectedPartId, NewTransform, Error))
        {
            if (DetailsView.IsValid()) DetailsView->SetObject(EditingAsset);
            if (PreviewViewport.IsValid()) PreviewViewport->RefreshPreview();
        }
        return;
    }
}

#undef LOCTEXT_NAMESPACE
