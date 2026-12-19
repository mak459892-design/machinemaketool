#pragma once

#include "CoreMinimal.h"
#include "VehicleAuthoringData.h"
#include "VehiclePhase4Data.h"
#include "VehiclePerformanceCalculator.h"

struct VEHICLEENGINESIMULATORRUNTIME_API FVehicleAnalysisCalculator
{
    static FBrakeAnalysisResult EstimateBraking(float MassKg, float SpeedKph, float TireGrip, float FrontBrakeBias);
    static TArray<FAeroSweepSample> SweepAerodynamics(const FAerodynamicsData& Aero, float MinSpeedKph, float MaxSpeedKph, int32 SampleCount);
    static TArray<FSuspensionAnalysisSample> SampleSuspension(const FSuspensionCornerData& Suspension, float MinTravelM, float MaxTravelM, int32 SampleCount);
};
