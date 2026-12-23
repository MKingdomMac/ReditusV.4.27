// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class Chapter1Reditus : ModuleRules
{
	public Chapter1Reditus(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.Add("ReditusEnemyDeath");
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore", "Paper2D", "Pixel2D", "PaperZD" });

        PrivateDependencyModuleNames.AddRange(new string[] { "ReditusQuestNPC", "ReditusTableBuffs", "AIModule", "LevelSequence", "MovieScene", "DialoguePlugin", "MinimapPlugin", "ProceduralMeshComponent" });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}


