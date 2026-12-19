#include "Kn5ConverterBridge.h"
#include "Misc/Paths.h"

namespace
{
    FString Quote(const FString& Value)
    {
        FString Escaped = Value;
        Escaped.ReplaceInline(TEXT("\\"), TEXT("/"));
        Escaped.ReplaceInline(TEXT("\""), TEXT("\\\""));
        return FString::Printf(TEXT("\"%s\""), *Escaped);
    }
}

FKn5ConverterValidation UKn5ConverterBridge::ValidateSettings(const FKn5ConverterSettings& Settings)
{
    FKn5ConverterValidation Result;
    if (Settings.PythonExecutable.IsEmpty())
    {
        Result.Errors.Add(TEXT("PythonExecutable is empty."));
    }
    if (Settings.ConverterRoot.IsEmpty())
    {
        Result.Errors.Add(TEXT("ConverterRoot must point to the supplied KN5-to-Unreal-converter directory."));
    }
    else if (!FPaths::FileExists(FPaths::Combine(Settings.ConverterRoot, TEXT("kn5conv.py"))))
    {
        Result.Errors.Add(TEXT("ConverterRoot does not contain kn5conv.py."));
    }
    if (Settings.UnrealImportScript.IsEmpty())
    {
        Result.Errors.Add(TEXT("UnrealImportScript is empty."));
    }
    else if (!FPaths::FileExists(Settings.UnrealImportScript))
    {
        Result.Warnings.Add(TEXT("UnrealImportScript does not exist on this machine yet."));
    }
    if (Settings.OutputDirectory.IsEmpty())
    {
        Result.Errors.Add(TEXT("OutputDirectory is empty."));
    }
    Result.bValid = Result.Errors.Num() == 0;
    return Result;
}

FString UKn5ConverterBridge::BuildTrackConvertCommand(const FKn5ConverterSettings& Settings, const FString& InputTrackFolder)
{
    FString Command = FString::Printf(TEXT("%s %s %s %s"), *Quote(Settings.PythonExecutable), *Quote(FPaths::Combine(Settings.ConverterRoot, TEXT("kn5conv.py"))), *Quote(InputTrackFolder), *Quote(Settings.OutputDirectory));
    if (Settings.bIncludeInactive) Command += TEXT(" --include-inactive");
    if (Settings.bVerbose) Command += TEXT(" -v");
    return Command;
}

FString UKn5ConverterBridge::BuildUnrealImportCommand(const FKn5ConverterSettings& Settings, const FString& ManifestPath)
{
    return FString::Printf(TEXT("py %s %s --dest /Game/Vehicles"), *Quote(Settings.UnrealImportScript), *Quote(ManifestPath));
}
