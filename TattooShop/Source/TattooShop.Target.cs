using UnrealBuildTool;
public class TattooShopTarget : TargetRules
{
	public TattooShopTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TattooShop");
	}
}
