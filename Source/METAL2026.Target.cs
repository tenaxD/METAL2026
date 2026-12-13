

using UnrealBuildTool;
using System.Collections.Generic;

public class METAL2026Target : TargetRules
{
	public METAL2026Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;

		ExtraModuleNames.AddRange( new string[] { "METAL2026" } );
	}
}
