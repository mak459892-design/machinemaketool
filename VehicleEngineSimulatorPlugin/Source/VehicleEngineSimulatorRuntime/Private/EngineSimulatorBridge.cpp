#include "EngineSimulatorBridge.h"

bool UEngineSimulatorBridge::IsConfigured() const
{
    return !Source.ScriptFile.IsEmpty() && !Source.EngineNode.IsEmpty() && OutputCurve.Num() > 0;
}

void UEngineSimulatorBridge::Configure(const FEngineSimulatorSource& InSource, const TArray<FEngineOutputPoint>& InCurve)
{
    Source = InSource;
    OutputCurve = InCurve;
    for (FEngineOutputPoint& Point : OutputCurve)
    {
        Point.RecalculatePower();
    }
    OutputCurve.Sort([](const FEngineOutputPoint& A, const FEngineOutputPoint& B) { return A.RPM < B.RPM; });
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
