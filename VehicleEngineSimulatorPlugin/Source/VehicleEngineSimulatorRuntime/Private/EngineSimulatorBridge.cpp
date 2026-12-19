#include "EngineSimulatorBridge.h"

bool UEngineSimulatorBridge::IsConfigured() const
{
    return !Source.ScriptFile.IsEmpty() && !Source.EngineNode.IsEmpty() && OutputCurve.Num() > 0;
}

void UEngineSimulatorBridge::Configure(const FEngineSimulatorSource& InSource, const TArray<FEngineOutputPoint>& InCurve)
{
    Source = InSource;
    OutputCurve = InCurve;
    RecalculateOutputCurve(OutputCurve, EEngineDataSource::Unknown, true);
}

bool UEngineSimulatorBridge::GetTorqueAndPowerAtRPM(float RPM, float& OutTorqueNm, float& OutPowerKw) const
{
    OutTorqueNm = 0.0f;
    OutPowerKw = 0.0f;
    if (OutputCurve.Num() == 0)
    {
        return false;
    }

    if (RPM <= OutputCurve[0].RPM)
    {
        OutTorqueNm = OutputCurve[0].TorqueNm;
    }
    else if (RPM >= OutputCurve.Last().RPM)
    {
        OutTorqueNm = OutputCurve.Last().TorqueNm;
    }
    else
    {
        for (int32 Index = 1; Index < OutputCurve.Num(); ++Index)
        {
            const FEngineOutputPoint& A = OutputCurve[Index - 1];
            const FEngineOutputPoint& B = OutputCurve[Index];
            if (RPM <= B.RPM)
            {
                const float Alpha = FMath::GetRangePct(A.RPM, B.RPM, RPM);
                OutTorqueNm = FMath::Lerp(A.TorqueNm, B.TorqueNm, Alpha);
                break;
            }
        }
    }

    OutPowerKw = OutTorqueNm * RPM * 2.0f * PI / 60000.0f;
    return true;
}

FEngineOutputSummary UEngineSimulatorBridge::CalculateOutputSummary(const TArray<FEngineOutputPoint>& Curve)
{
    FEngineOutputSummary Summary;
    if (Curve.Num() == 0) return Summary;

    bool bHasSource = false;
    EEngineDataSource FirstSource = EEngineDataSource::Unknown;
    float LowestRpm = TNumericLimits<float>::Max();
    for (const FEngineOutputPoint& Point : Curve)
    {
        const float Rpm = FMath::Max(0.0f, Point.RPM);
        const float Torque = FMath::Max(0.0f, Point.TorqueNm);
        const float Power = Torque * Rpm * 2.0f * PI / 60000.0f;
        Summary.MaximumRpm = FMath::Max(Summary.MaximumRpm, Rpm);
        if (Rpm > 0.0f && Rpm < LowestRpm) LowestRpm = Rpm;
        if (Torque > Summary.PeakTorqueNm)
        {
            Summary.PeakTorqueNm = Torque;
            Summary.PeakTorqueRpm = Rpm;
        }
        if (Power > Summary.PeakPowerKw)
        {
            Summary.PeakPowerKw = Power;
            Summary.PeakPowerRpm = Rpm;
        }
        if (!bHasSource)
        {
            FirstSource = Point.DataSource;
            bHasSource = true;
        }
        else if (FirstSource != Point.DataSource)
        {
            Summary.bContainsMixedSources = true;
        }
    }
    Summary.IdleRpm = LowestRpm == TNumericLimits<float>::Max() ? 0.0f : LowestRpm;
    Summary.Source = Summary.bContainsMixedSources ? EEngineDataSource::Unknown : FirstSource;
    return Summary;
}

void UEngineSimulatorBridge::RecalculateOutputCurve(TArray<FEngineOutputPoint>& Curve, EEngineDataSource Source, bool bPreserveUserEditedPoints)
{
    for (FEngineOutputPoint& Point : Curve)
    {
        if (bPreserveUserEditedPoints && Point.bUserEdited)
        {
            Point.RecalculatePower();
            continue;
        }
        Point.RPM = FMath::Max(0.0f, Point.RPM);
        Point.TorqueNm = FMath::Max(0.0f, Point.TorqueNm);
        Point.DataSource = Source;
        Point.RecalculatePower();
    }
    Curve.Sort([](const FEngineOutputPoint& A, const FEngineOutputPoint& B)
    {
        return A.RPM < B.RPM;
    });
}
