#include "VehiclePerformanceCalculator.h"

float FVehiclePerformanceCalculator::CalculateWheelTorque(float EngineTorqueNm, float GearRatio, float FinalDriveRatio, float DrivelineEfficiency)
{
    return EngineTorqueNm * GearRatio * FinalDriveRatio * FMath::Clamp(DrivelineEfficiency, 0.0f, 1.0f);
}

float FVehiclePerformanceCalculator::CalculateVehicleSpeedKph(float EngineRPM, float WheelRadiusM, float GearRatio, float FinalDriveRatio)
{
    const float TotalRatio = GearRatio * FinalDriveRatio;
    if (EngineRPM <= 0.0f || WheelRadiusM <= 0.0f || FMath::IsNearlyZero(TotalRatio))
    {
        return 0.0f;
    }
    const float WheelRpm = EngineRPM / TotalRatio;
    return WheelRpm * (2.0f * PI * WheelRadiusM) * 60.0f / 1000.0f;
}

void FVehiclePerformanceCalculator::CalculateAerodynamicForces(float SpeedMps, const FAerodynamicsData& Aero, float& OutDownforceN, float& OutDragN, float AirDensityKgPerM3)
{
    const float DynamicPressure = 0.5f * FMath::Max(0.0f, AirDensityKgPerM3) * FMath::Square(FMath::Max(0.0f, SpeedMps));
    OutDownforceN = DynamicPressure * Aero.LiftCoefficient * FMath::Max(0.0f, Aero.FrontalAreaM2);
    OutDragN = DynamicPressure * Aero.DragCoefficient * FMath::Max(0.0f, Aero.FrontalAreaM2);
}

float FVehiclePerformanceCalculator::EstimateBrakingDistanceM(float SpeedMps, float FrictionCoefficient, float Gravity)
{
    const float EffectiveFriction = FMath::Max(KINDA_SMALL_NUMBER, FrictionCoefficient);
    return FMath::Square(FMath::Max(0.0f, SpeedMps)) / (2.0f * EffectiveFriction * FMath::Max(KINDA_SMALL_NUMBER, Gravity));
}
