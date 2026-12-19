#include "EngineSimulatorResultImporter.h"

#include "EngineSimulatorBridge.h"
#include "Misc/DefaultValueHelper.h"

namespace
{
    FString NormalizeColumnName(FString Value)
    {
        Value.TrimStartAndEndInline();
        Value.ReplaceInline(TEXT("\""), TEXT(""));
        Value.ReplaceInline(TEXT(" "), TEXT(""));
        Value.ReplaceInline(TEXT("-"), TEXT("_"));
        return Value.ToLower();
    }

    TArray<FString> SplitCsvRow(const FString& Row)
    {
        TArray<FString> Values;
        FString Current;
        bool bInQuotes = false;
        for (int32 Index = 0; Index < Row.Len(); ++Index)
        {
            const TCHAR Character = Row[Index];
            if (Character == TEXT('"'))
            {
                bInQuotes = !bInQuotes;
                continue;
            }
            if (Character == TEXT(',') && !bInQuotes)
            {
                Values.Add(Current);
                Current.Reset();
                continue;
            }
            Current.AppendChar(Character);
        }
        Values.Add(Current);
        return Values;
    }

    bool ParseNonNegativeFloat(const FString& Text, float& OutValue)
    {
        FString Value = Text;
        Value.TrimStartAndEndInline();
        return FDefaultValueHelper::ParseFloat(Value, OutValue) && FMath::IsFinite(OutValue) && OutValue >= 0.0f;
    }
}

FEngineOutputImportResult FEngineSimulatorResultImporter::ImportCsvText(const FString& CsvText)
{
    FEngineOutputImportResult Result;
    TArray<FString> Lines;
    CsvText.ParseIntoArrayLines(Lines, true);
    if (Lines.Num() < 2)
    {
        Result.Errors.Add(TEXT("CSV must contain a header and at least one data row."));
        return Result;
    }

    const TArray<FString> HeaderCells = SplitCsvRow(Lines[0]);
    int32 RpmColumn = INDEX_NONE;
    int32 TorqueColumn = INDEX_NONE;
    int32 PowerColumn = INDEX_NONE;
    for (int32 Index = 0; Index < HeaderCells.Num(); ++Index)
    {
        const FString Column = NormalizeColumnName(HeaderCells[Index]);
        if (Column == TEXT("rpm")) RpmColumn = Index;
        else if (Column == TEXT("torque_nm")) TorqueColumn = Index;
        else if (Column == TEXT("power_kw")) PowerColumn = Index;
    }
    if (RpmColumn == INDEX_NONE) Result.Errors.Add(TEXT("CSV is missing the required rpm column."));
    if (TorqueColumn == INDEX_NONE) Result.Errors.Add(TEXT("CSV is missing the required torque_nm column."));
    if (Result.Errors.Num() > 0) return Result;

    for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
    {
        const TArray<FString> Cells = SplitCsvRow(Lines[LineIndex]);
        if (Cells.Num() <= FMath::Max(RpmColumn, TorqueColumn))
        {
            Result.Errors.Add(FString::Printf(TEXT("CSV row %d has too few columns."), LineIndex + 1));
            continue;
        }
        FEngineOutputPoint Point;
        if (!ParseNonNegativeFloat(Cells[RpmColumn], Point.RPM) || !ParseNonNegativeFloat(Cells[TorqueColumn], Point.TorqueNm))
        {
            Result.Errors.Add(FString::Printf(TEXT("CSV row %d contains invalid or negative RPM/Torque."), LineIndex + 1));
            continue;
        }
        Point.DataSource = EEngineDataSource::EngineSimulatorCalculated;
        Point.bUserEdited = false;
        Point.RecalculatePower();
        Result.Points.Add(Point);
    }

    Result.Points.Sort([](const FEngineOutputPoint& A, const FEngineOutputPoint& B)
    {
        return A.RPM < B.RPM;
    });
    for (int32 Index = 1; Index < Result.Points.Num(); ++Index)
    {
        if (FMath::IsNearlyEqual(Result.Points[Index - 1].RPM, Result.Points[Index].RPM))
        {
            Result.Errors.Add(FString::Printf(TEXT("CSV contains duplicate RPM %.3f."), Result.Points[Index].RPM));
        }
    }
    if (PowerColumn != INDEX_NONE)
    {
        Result.bPowerColumnIgnoredAndRecomputed = true;
        Result.Warnings.Add(TEXT("power_kw column was ignored; Power was recomputed from torque_nm and rpm."));
    }
    if (Result.Points.Num() == 0) Result.Errors.Add(TEXT("CSV did not contain any valid result points."));
    Result.bSucceeded = Result.Errors.Num() == 0;
    return Result;
}

bool FEngineSimulatorResultImporter::ApplyToAsset(UVehicleDataAsset& Asset, const FEngineOutputImportResult& ImportResult, FString& OutError)
{
    OutError.Reset();
    if (!ImportResult.bSucceeded || ImportResult.Points.Num() == 0)
    {
        OutError = TEXT("Only a successful non-empty Engine Simulator result import can be applied.");
        return false;
    }
    Asset.Modify();
    Asset.EngineOutputCurve = ImportResult.Points;
    UEngineSimulatorBridge::RecalculateOutputCurve(Asset.EngineOutputCurve, EEngineDataSource::EngineSimulatorCalculated, false);
    Asset.EngineOutputSummary = UEngineSimulatorBridge::CalculateOutputSummary(Asset.EngineOutputCurve);
    Asset.EngineSimulatorSyncState = TEXT("Engine Simulator calculated output imported; source CSV retained by caller");
    Asset.MarkPackageDirty();
    return true;
}
