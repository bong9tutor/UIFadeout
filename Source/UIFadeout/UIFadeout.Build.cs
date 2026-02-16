// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class UIFadeout : ModuleRules
{
	public UIFadeout(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"UIFadeout",
			"UIFadeout/Variant_Platforming",
			"UIFadeout/Variant_Platforming/Animation",
			"UIFadeout/Variant_Combat",
			"UIFadeout/Variant_Combat/AI",
			"UIFadeout/Variant_Combat/Animation",
			"UIFadeout/Variant_Combat/Gameplay",
			"UIFadeout/Variant_Combat/Interfaces",
			"UIFadeout/Variant_Combat/UI",
			"UIFadeout/Variant_SideScrolling",
			"UIFadeout/Variant_SideScrolling/AI",
			"UIFadeout/Variant_SideScrolling/Gameplay",
			"UIFadeout/Variant_SideScrolling/Interfaces",
			"UIFadeout/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
