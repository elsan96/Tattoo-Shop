using UnrealBuildTool;
public class TattooShopEditorTarget : TargetRules
{
	public TattooShopEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TattooShop");
	}
}
