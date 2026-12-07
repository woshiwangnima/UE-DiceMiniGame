// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class DiceMiniGame : ModuleRules
{
	public DiceMiniGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 公共接口（Other 模块能 include 的只有 Public/ 下的东西）
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			// UDiceUIThemeSettings : UDeveloperSettings（Project Settings 里的 UI 美术参数）
			"DeveloperSettings",
		});

		// 仅本模块内部实现使用
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"DeveloperSettings",
			"ProceduralMeshComponent",
		});
	}
}
