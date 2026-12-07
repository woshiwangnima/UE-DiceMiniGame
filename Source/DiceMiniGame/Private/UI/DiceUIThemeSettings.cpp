// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceUIThemeSettings.h"

#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPath.h"

UDiceUIThemeSettings::UDiceUIThemeSettings()
{
	// 材质在 /Game/UI/Materials 下由工具脚本生成（Scripts/build_ui_materials.py）。
	// 用软引用：工程里没有这些资产时不会硬崩，UI 会退化成纯色圆角笔刷。
	InkFieldMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_InkField.M_UI_InkField")));
	SlabMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_Slab.M_UI_Slab")));
	DieTileMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_DieTile.M_UI_DieTile")));
	PaneMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_PaneFrame.M_UI_PaneFrame")));
	RuneMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_Rune.M_UI_Rune")));
	PanelMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/UI/Materials/M_UI_Panel.M_UI_Panel")));

	CategoryName = TEXT("Game");
	SectionName = TEXT("Dice UI 主题");
}
