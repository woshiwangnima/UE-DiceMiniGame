// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceSkillDefinition.generated.h"

/** 技能定义（数据驱动）。本轮只做「定义 + UI 展示 + 触发入口」，具体效果按需接入。 */
USTRUCT(BlueprintType)
struct FDiceSkillDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FName SkillId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FText Description;

	/** true = 主动技能（每局有限次数）；false = 被动。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	bool bActive = false;

	/** 主动技能每局的可用次数（被动忽略）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill", meta = (ClampMin = "0"))
	int32 Charges = 1;
};
