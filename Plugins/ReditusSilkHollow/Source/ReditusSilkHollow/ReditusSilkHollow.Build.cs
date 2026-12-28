using UnrealBuildTool;
public class ReditusSilkHollow : ModuleRules
{
    public ReditusSilkHollow(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LevelSequence" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Paper2D", "MovieScene", "MovieSceneTracks", "ReditusQuestNPC" });
    }
}
