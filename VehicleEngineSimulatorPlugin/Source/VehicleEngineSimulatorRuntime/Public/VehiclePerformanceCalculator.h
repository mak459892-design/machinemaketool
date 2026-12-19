#pragma once

#include "CoreMinimal.h"
#include "VehicleAuthoringData.h"
#include "VehicleDataTypes.h"

struct VEHICLEENGINESIMULATORRUNTIME_API FVehiclePerformanceCalculator
{
    static float CalculateWheelTorque(float EngineTorqueNm, float GearRatio, float FinalDriveRatio, float DrivelineEfficiency = 0.9f);
    static float CalculateVehicleSpeedKph(float EngineRPM, float WheelRadiusM, float GearRatio, float FinalDriveRatio);
    static void CalculateAerodynamicForces(float SpeedMps, const FAerodynamicsData& Aero, float& OutDownforceN, float& OutDragN, float AirDensityKgPerM3 = 1.225f);
    static float EstimateBrakingDistanceM(float SpeedMps, float FrictionCoefficient, float Gravity = 9.80665f);
};
