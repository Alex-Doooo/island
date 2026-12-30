using UnrealBuildTool;

public class Island : ModuleRules
{
    public Island(ReadOnlyTargetRules Target) : base(Target)
    {
        if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AnimGraph", "BlueprintGraph", "AnimationBlueprintLibrary", "MeshDescription", "StaticMeshDescription", "KismetCompiler" });
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "AIModule", "GameplayTasks" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "InputCore", "EnhancedInput", "GameplayTags",
            "AnimGraphRuntime", "MotionWarping", "PoseSearch", "Chooser",
            "AnimationWarpingRuntime", "AnimationLocomotionLibraryRuntime", "BlendStack",
            "NavigationSystem",
            "StateTreeModule", "GameplayStateTreeModule"
        });
    }
}
