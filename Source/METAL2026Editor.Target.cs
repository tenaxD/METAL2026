

using UnrealBuildTool;
using System.Collections.Generic;

public class METAL2026EditorTarget : TargetRules
{
	public METAL2026EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;

		ExtraModuleNames.AddRange( new string[] { "METAL2026" } );
	}
}
