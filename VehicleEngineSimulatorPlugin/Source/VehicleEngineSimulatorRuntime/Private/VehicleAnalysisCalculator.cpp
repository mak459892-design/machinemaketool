#include "VehicleAnalysisCalculator.h"

FBrakeAnalysisResult FVehicleAnalysisCalculator::EstimateBraking(float MassKg, float SpeedKph, float TireGrip, float FrontBrakeBias)
{
    FBrakeAnalysisResult Result;
    Result.InitialSpeedKph = FMath::Max(0.0f, SpeedKph);
    Result.FrontLoadRatio = FMath::Clamp(FrontBrakeBias, 0.0f, 1.0f);
    const float SpeedMps = Result.InitialSpeedKph / 3.6f;
    Result.EstimatedStoppingDistanceMeters = FVehiclePerformanceCalculator::EstimateBrakingDistanceM(SpeedMps, TireGrip);
    Result.bIsSimplifiedEstimate = true;
    return Result;
}

TArray<FAeroSweepSample> FVehicleAnalysisCalculator::SweepAerodynamics(const FAerodynamicsData& Aero, float MinSpeedKph, float MaxSpeedKph, int32 SampleCount)
{
    TArray<FAeroSweepSample> Results;
    const int32 Count = FMath::Max(2, SampleCount);
    Results.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float Alpha = static_cast<float>(Index) / static_cast<float>(Count - 1);
        const float SpeedKph = FMath::Lerp(FMath::Max(0.0f, MinSpeedKph), FMath::Max(MinSpeedKph, MaxSpeedKph), Alpha);
        FAeroSweepSample Sample;
        Sample.SpeedKph = SpeedKph;
        FVehiclePerformanceCalculator::CalculateAerodynamicForces(SpeedKph / 3.6f, Aero, Sample.DownforceNewton, Sample.DragNewton);
        Results.Add(Sample);
    }
    return Results;
}

TArray<FSuspensionAnalysisSample> FVehicleAnalysisCalculator::SampleSuspension(const FSuspensionCornerData& Suspension, float MinTravelM, float MaxTravelM, int32 SampleCount)
{
    TArray<FSuspensionAnalysisSample> Results;
    const int32 Count = FMath::Max(2, SampleCount);
    Results.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float Alpha = static_cast<float>(Index) / static_cast<float>(Count - 1);
        FSuspensionAnalysisSample Sample;
        Sample.TravelMeters = FMath::Lerp(MinTravelM, MaxTravelM, Alpha);
        // This is a clearly-labelled first-order preview, not a kinematic solver.
        Sample.CamberDegrees = Suspension.StaticCamberDegrees - Sample.TravelMeters * 2.0f;
        Sample.ToeDegrees = Suspension.StaticToeDegrees + Sample.TravelMeters * 0.5f;
        Sample.RollCenterHeightMeters = 0.0f;
        Results.Add(Sample);
    }
    return Results;
}
