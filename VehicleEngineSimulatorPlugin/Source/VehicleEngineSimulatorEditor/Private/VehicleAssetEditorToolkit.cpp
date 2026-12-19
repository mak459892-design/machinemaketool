#include "VehicleAssetEditorToolkit.h"

#include "Editor.h"
#include "PropertyEditorModule.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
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

void FVehicleAssetEditorToolkit::RegisterTabSpawners(const TSharedRef<FTabManager>& TabManager)
{
    FAssetEditorToolkit::RegisterTabSpawners(TabManager);
    TabManager->RegisterTabSpawner(VehicleEditorTabs::Main, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnMainTab)).SetDisplayName(LOCTEXT("MainTab", "Vehicle Preview"));
    TabManager->RegisterTabSpawner(VehicleEditorTabs::Parts, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnPartsTab)).SetDisplayName(LOCTEXT("PartsTab", "Parts"));
    TabManager->RegisterTabSpawner(VehicleEditorTabs::Details, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnDetailsTab)).SetDisplayName(LOCTEXT("DetailsTab", "Details"));
    TabManager->RegisterTabSpawner(VehicleEditorTabs::Validation, FOnSpawnTab::CreateSP(this, &FVehicleAssetEditorToolkit::SpawnValidationTab)).SetDisplayName(LOCTEXT("ValidationTab", "Validation"));
}

void FVehicleAssetEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& TabManager)
{
    TabManager->UnregisterTabSpawner(VehicleEditorTabs::Main);
    TabManager->UnregisterTabSpawner(VehicleEditorTabs::Parts);
    TabManager->UnregisterTabSpawner(VehicleEditorTabs::Details);
    TabManager->UnregisterTabSpawner(VehicleEditorTabs::Validation);
    FAssetEditorToolkit::UnregisterTabSpawners(TabManager);
}

TSharedRef<SDockTab> FVehicleAssetEditorToolkit::SpawnMainTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).Label(LOCTEXT("PreviewLabel", "Vehicle Preview"))
        [SNew(SBorder)
            .Padding(16.0f)
            .BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
            [SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                [SNew(STextBlock).Text(LOCTEXT("PreviewTitle", "3D Vehicle Preview"))]
                + SVerticalBox::Slot().FillHeight(1.0f)
                [SNew(SBorder)
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .BorderImage(FAppStyle::GetBrush("Brushes.Panel"))
                    [SNew(STextBlock).Text(LOCTEXT("PreviewPlaceholder", "Preview viewport\nPhase 6 foundation: preview scene and asset components are connected in the next increment."))]]]];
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
        [SNew(SBorder).Padding(6.0f)[SNew(STreeView<TSharedPtr<FString>>)
            .TreeItemsSource(&PartItems)
            .OnGenerateRow_Lambda([](TSharedPtr<FString> Item, const TSharedRef<STableViewBase>& OwnerTable)
            {
                return SNew(STableRow<TSharedPtr<FString>>, OwnerTable)[SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : FString(TEXT("<unnamed>"))))];
            })
            .OnGetChildren_Lambda([](TSharedPtr<FString>, TArray<TSharedPtr<FString>>& OutChildren) {})]];
}

void FVehicleAssetEditorToolkit::BuildPartItems()
{
    PartItems.Reset();
    if (!EditingAsset) return;
    for (const FVehiclePartData& Part : EditingAsset->Parts)
    {
        const FString Label = FString::Printf(TEXT("%s  [%s]  %.2f kg"), *Part.PartId.ToString(), *Part.Category.ToString(), Part.MassKg);
        PartItems.Add(MakeShared<FString>(Label));
    }
}

#undef LOCTEXT_NAMESPACE
