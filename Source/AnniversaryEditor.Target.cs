using UnrealBuildTool;

public class AnniversaryEditorTarget : TargetRules
{
	public AnniversaryEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Anniversary");
	}
}
