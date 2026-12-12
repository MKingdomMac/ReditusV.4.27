// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TileMapEditor : ModuleRules
{
    public TileMapEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage =
            ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        // UE4.27 has no public brush registration API. Wrap its existing brush
        // instances; native Landscape tools and transactions still own editing.
        PrivateIncludePaths.Add(System.IO.Path.Combine(EngineDirectory, "Source/Editor/LandscapeEditor/Private"));

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Projects",
                "InputCore",
                "UnrealEd",
                "ToolMenus",
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "TileMapRuntime",
                "AssetRegistry",
                "AssetTools",
                "RawMesh",
                "ProceduralMeshComponent",
                "Landscape",
                "LandscapeEditor",
                "LandscapeEditorUtilities",
                "Foliage",
                "EditorStyle"
            }
        );
    }
}
