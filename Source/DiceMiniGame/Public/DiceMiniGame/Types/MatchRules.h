// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceAiLevel.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "MatchRules.generated.h"

/** 一局的规则选项。对齐 GDD 16.2「自动向上对齐作为对局选项存入 MatchRules」。 */
USTRUCT(BlueprintType)
struct FMatchRules
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rules")
	EDiceScoreMode ScoreMode = EDiceScoreMode::Standard;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
	EDiceAiLevel AiLevel = EDiceAiLevel::Normal;

	UPROPERTY(BlueprintReadOnly, Category="Rules")
	TArray<FName> CharacterIds;
	bool HasRole(int32 Side, FName Id) const { return CharacterIds.IsValidIndex(Side) && CharacterIds[Side] == Id; }

	/** 骰子被消灭时自动向上对齐（GDD 4.5，默认关闭）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rules")
	bool bAutoAlignAfterDestroy = false;

	/** 自由放置（可悬空指定格位）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rules")
	bool bFreePlacement = false;

	/** 底部免疫（每列最低一枚不被摧毁）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rules")
	bool bBottomImmune = false;

	/** 对局种子：所有掷骰由它派生（GDD 16.3）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rules")
	int32 MatchSeed = 20261207;
};
