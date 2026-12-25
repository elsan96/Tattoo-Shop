using UnrealBuildTool;
public class TattooShop : ModuleRules
{
	public TattooShop(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "NetCore", "Json", "UMG" });
	}
}
