using UnrealBuildTool;

public class Island : ModuleRules
{
    public Island(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "InputCore", "EnhancedInput", "AIModule", "GameplayTags", "MotionWarping"
        });
    }
}
