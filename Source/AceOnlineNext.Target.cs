using UnrealBuildTool;
using System.Collections.Generic;

public class AceOnlineNextTarget : TargetRules
{
	public AceOnlineNextTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AceOnlineNext");
	}
}
