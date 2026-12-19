#include "VehicleImportInspector.h"
#include "Misc/Paths.h"

namespace
{
    bool HasPrefix(const TArray<uint8>& Bytes, const ANSICHAR* Prefix, int32 Length)
    {
        if (Bytes.Num() < Length)
        {
            return false;
        }
        for (int32 Index = 0; Index < Length; ++Index)
        {
            if (Bytes[Index] != static_cast<uint8>(Prefix[Index]))
            {
                return false;
            }
        }
        return true;
    }
}

FVehicleImportReport FVehicleImportInspector::Inspect(const FString& Filename, const TArray<uint8>& HeaderBytes)
{
    FVehicleImportReport Report;
    const FString Extension = FPaths::GetExtension(Filename, false).ToLower();
    if (Extension == TEXT("fbx")) Report.DetectedFormat = EVehicleSourceFormat::FBX;
    else if (Extension == TEXT("obj")) Report.DetectedFormat = EVehicleSourceFormat::OBJ;
    else if (Extension == TEXT("gltf")) Report.DetectedFormat = EVehicleSourceFormat::glTF;
    else if (Extension == TEXT("glb")) Report.DetectedFormat = EVehicleSourceFormat::GLB;
    else if (Extension == TEXT("kn5")) Report.DetectedFormat = EVehicleSourceFormat::KN5;
    else Report.DetectedFormat = EVehicleSourceFormat::Unknown;

    if (Report.DetectedFormat == EVehicleSourceFormat::GLB)
    {
        Report.bHeaderRecognized = HasPrefix(HeaderBytes, "glTF", 4);
        Report.bConversionSupported = Report.bHeaderRecognized;
        if (!Report.bHeaderRecognized) Report.Errors.Add(TEXT("GLB header is not recognized."));
    }
    else if (Report.DetectedFormat == EVehicleSourceFormat::KN5)
    {
        const FKn5CapabilityReport Kn5 = InspectKn5(HeaderBytes);
        Report.bHeaderRecognized = Kn5.bHeaderRecognized;
        Report.bConversionSupported = Kn5.bMeshConversionSupported;
        Report.Warnings.Append(Kn5.Warnings);
        Report.Errors.Append(Kn5.UnsupportedSections);
    }
    else if (Report.DetectedFormat != EVehicleSourceFormat::Unknown)
    {
        Report.bHeaderRecognized = true;
        Report.bConversionSupported = true;
        Report.ConvertedData.Add(TEXT("Format identity recorded; UE conversion is delegated to the format importer."));
    }
    else
    {
        Report.Warnings.Add(TEXT("Unknown extension; no conversion was attempted."));
    }
    return Report;
}

FKn5CapabilityReport FVehicleImportInspector::InspectKn5(const TArray<uint8>& HeaderBytes)
{
    FKn5CapabilityReport Report;
    // KN5 is intentionally not guessed from an unverified magic value. The actual
    // parser must be added only after the supported KN5 specification is confirmed.
    Report.Warnings.Add(TEXT("KN5 parser is a technical-validation boundary; no mesh or material data is inferred."));
    Report.UnsupportedSections.Add(TEXT("KN5 header/version/mesh/material parser"));
    if (HeaderBytes.Num() == 0)
    {
        Report.Warnings.Add(TEXT("No KN5 header bytes were supplied."));
    }
    return Report;
}
