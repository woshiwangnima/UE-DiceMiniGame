// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DiceSkillDefinition.h"
#include "DiceCharacterDefinition.generated.h"

/**
 * 角色定义（数据驱动）：骰袋 + 默认棋盘形状 + 被动 + 技能。
 * 对齐 GDD 8.1：骰袋 / 棋盘 / 被动 / 主动技能四件套。
 */
USTRUCT(BlueprintType)
struct FDiceCharacterDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FName CharacterId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FText Tagline;

	/** 角色代表色（UI 用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FLinearColor AccentColor = FLinearColor(0.95f, 0.78f, 0.36f);

	/** 骰袋（骰型数量 + 逐面权重 + 每轮抽取）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	FDiceBagConfig Bag;

	/** 默认棋盘形状（列高）；UI 里可被玩家改写。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TArray<int32> DefaultShape;

	/** 被动：自由放置（可悬空）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	bool bFreePlacement = false;

	/** 被动：底部免疫（每列最低一枚不被摧毁）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	bool bBottomImmune = false;

	/** 被动：每轮额外投入的骰子数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	int32 ExtraRolls = 0;

	/** 技能列表（主动 / 被动）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
	TArray<FDiceSkillDefinition> Skills;

	/** 被动技能描述拼成一行（UI 展示用）。 */
	FText MakePassiveSummary() const
	{
		TArray<FString> Parts;
		if (bFreePlacement)
		{
			Parts.Add(TEXT("自由放置"));
		}
		if (bBottomImmune)
		{
			Parts.Add(TEXT("底部免疫"));
		}
		if (ExtraRolls > 0)
		{
			Parts.Add(FString::Printf(TEXT("每轮多抽 %d"), ExtraRolls));
		}
		return FText::FromString(Parts.Num() > 0 ? FString::Join(Parts, TEXT(" · ")) : TEXT("无被动"));
	}
};
