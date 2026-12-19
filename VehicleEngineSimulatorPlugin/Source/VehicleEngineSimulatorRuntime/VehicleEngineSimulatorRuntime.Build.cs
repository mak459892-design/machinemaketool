using UnrealBuildTool;

public class VehicleEngineSimulatorRuntime : ModuleRules
{
    public VehicleEngineSimulatorRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "Json" });
    }
}
