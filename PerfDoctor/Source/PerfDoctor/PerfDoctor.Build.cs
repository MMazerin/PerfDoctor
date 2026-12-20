using UnrealBuildTool;

public class PerfDoctor : ModuleRules
{
    public PerfDoctor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "Slate", "SlateCore",
            "ToolMenus", "RenderCore", "RHI", "InputCore", "ImageCore"
        });
    }
}
