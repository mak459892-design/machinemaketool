using UnrealBuildTool;

public class VehicleEngineSimulatorEditor : ModuleRules
{
    public VehicleEngineSimulatorEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "Slate", "SlateCore", "PropertyEditor", "VehicleEngineSimulatorRuntime" });
    }
}
