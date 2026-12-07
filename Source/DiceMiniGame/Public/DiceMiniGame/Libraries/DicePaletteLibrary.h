// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DicePaletteLibrary.generated.h"

/**
 * 统一的「色阶」配色接口：白 → 绿 → 蓝 → 紫 → 橙 → 红（由低到高）。
 *
 * 约定：
 *   - 骰型按面数占用色阶的低四档：D4=白、D6=绿、D8=蓝、D10=紫；
 *     橙 / 红留给后续更高面数（D12 / D20）或稀有度展示。
 *   - 所有 UI / 3D 表现都从这里取色，禁止各自写死颜色（GDD 12.4 可访问性 + 代码评审）。
 */
UCLASS()
class DICEMINIGAME_API UDicePaletteLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 色阶档数（6）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static int32 GetTierCount();

	/** 第 Tier 档颜色（0=白 … 5=红），越界自动夹紧。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static FLinearColor GetTierColor(int32 Tier);

	/** 第 Tier 档名字：白 / 绿 / 蓝 / 紫 / 橙 / 红。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static FText GetTierName(int32 Tier);

	/** 完整色阶（低 → 高）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static TArray<FLinearColor> GetAllTierColors();

	/** 骰型对应的色阶档：D4=0、D6=1、D8=2、D10=3。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static int32 GetDiceTier(EDiceType Type);

	/** 骰型颜色（UI 与 3D 骰子共用）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static FLinearColor GetDiceColor(EDiceType Type);

	/** 该底色上可读的文字色（浅底用墨色，深底用骨白）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Palette")
	static FLinearColor GetReadableTextColor(FLinearColor Background);
};
