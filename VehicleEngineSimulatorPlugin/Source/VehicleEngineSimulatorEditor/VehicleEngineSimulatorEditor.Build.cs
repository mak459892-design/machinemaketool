using UnrealBuildTool;

public class VehicleEngineSimulatorEditor : ModuleRules
{
    public VehicleEngineSimulatorEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetTools", "AdvancedPreviewScene", "Slate", "SlateCore", "PropertyEditor", "EditorWidgets", "InputCore", "Projects", "DesktopPlatform", "VehicleEngineSimulatorRuntime" });
    }
}
