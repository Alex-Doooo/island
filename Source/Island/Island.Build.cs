using UnrealBuildTool;

public class Island : ModuleRules
{
    public Island(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "InputCore", "EnhancedInput", "GameplayTags",
            "AnimGraphRuntime", "MotionWarping", "PoseSearch", "Chooser",
            "AnimationWarpingRuntime", "AnimationLocomotionLibraryRuntime", "BlendStack",
            "AIModule", "GameplayTasks", "NavigationSystem",
            "StateTreeModule", "GameplayStateTreeModule"
        });
    }
}
