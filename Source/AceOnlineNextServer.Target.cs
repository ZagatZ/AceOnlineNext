using UnrealBuildTool;
using System.Collections.Generic;

public class AceOnlineNextServerTarget : TargetRules
{
	public AceOnlineNextServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AceOnlineNext");

		// Enable Iris replication on dedicated server builds
		bUseIris = true;
	}
}
