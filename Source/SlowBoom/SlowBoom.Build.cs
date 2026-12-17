using UnrealBuildTool;

public class SlowBoom : ModuleRules
{
	public SlowBoom(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Json", "RenderCore", "SlateCore" });
	}
}
