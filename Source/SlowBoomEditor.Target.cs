using UnrealBuildTool;

public class SlowBoomEditorTarget : TargetRules
{
	public SlowBoomEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("SlowBoom");
	}
}
