// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Proj_Swing : ModuleRules
{
	public Proj_Swing(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "CableComponent", "ProceduralMeshComponent" });
	}
}
