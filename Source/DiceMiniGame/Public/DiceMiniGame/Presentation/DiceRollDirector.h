// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceRollDirector.generated.h"

/**
 * 掷骰导演（后端逻辑）。对齐 GDD 16.1 / 16.3：
 *   - 持有双方骰袋与对局种子；
 *   - 每轮按骰池数量不放回抽取、按面权重出点数；
 *   - 结果先于动画生成并缓存，表现层（ADiceRollTableView）只负责「演出来」。
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 掷骰导演"))
class DICEMINIGAME_API UDiceRollDirector : public UObject
{
	GENERATED_BODY()

public:
	/** 双方骰袋（索引 0 = 玩家，1 = 对手）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Director")
	TArray<FDiceBagConfig> Bags;

	/** 对局种子：同一种子 + 同一顺序完全可复现。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Director")
	int32 MatchSeed = 20261207;

	/** 已产出的骰子数量（DieId 计数器）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Director")
	int32 DieIdCounter = 0;

	/** 用默认骰袋初始化（圣羊 × 2）。 */
	UFUNCTION(BlueprintCallable, Category = "Director")
	void InitDefaultBags();

	/** 开局：重置种子与计数器。 */
	UFUNCTION(BlueprintCallable, Category = "Director")
	void StartMatch(int32 Seed);

	/** 掷出新一轮：返回 P0 / P1 两个骰池（结果已确定）。 */
	UFUNCTION(BlueprintCallable, Category = "Director")
	TArray<FDicePoolState> RollNewRound();

	/** 只算结果、不推进计数器（预览/AI 用）。 */
	UFUNCTION(BlueprintCallable, Category = "Director")
	TArray<FDicePoolState> PeekRound(int32 Seed) const;
};
