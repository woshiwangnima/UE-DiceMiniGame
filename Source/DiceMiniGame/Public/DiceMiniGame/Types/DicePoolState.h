// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Types/DiceRoll.h"
#include "DicePoolState.generated.h"

/**
 * 一方的骰池（GDD 5.3：双方各自骰池，仅所属方可选）。
 * 未被选走的骰子留在池里，即「弃骰区」。
 */
USTRUCT(BlueprintType)
struct FDicePoolState
{
	GENERATED_BODY()

	/** 掷出这批骰子的归属（0 / 1）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	int32 OwnerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	TArray<FDiceRoll> Dice;

	/** 当前选中待落子的 DieId；INDEX_NONE 表示未选择。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pool")
	int32 PendingDieId = INDEX_NONE;

	int32 Num() const { return Dice.Num(); }

	const FDiceRoll* FindDie(const int32 DieId) const
	{
		return Dice.FindByPredicate([DieId](const FDiceRoll& Die) { return Die.DieId == DieId; });
	}
};
