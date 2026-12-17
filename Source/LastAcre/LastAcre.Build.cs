using UnrealBuildTool;
public class LastAcre : ModuleRules
{
    public LastAcre(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","AudioMixer","Slate","SlateCore"});
    }
}
