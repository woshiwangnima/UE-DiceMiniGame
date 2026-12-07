// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DicePhase.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DiceBagState.h"
#include "DiceMiniGame/Types/DiceBoardState.h"
#include "DiceMiniGame/Types/DicePoolState.h"
#include "DiceMiniGame/Types/DiceRoll.h"
#include "DiceMiniGame/Types/MatchRules.h"
#include "DiceMatchSnapshot.generated.h"

/** 一局的只读快照：HUD 的唯一输入，UI 不直接接触对局逻辑。 */
USTRUCT(BlueprintType)
struct FDiceMatchSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	int32 Round = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	int32 MaxRounds = 9;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	EDicePhase Phase = EDicePhase::Roll;

	/** 当前行动方（0 / 1）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	int32 CurrentPicker = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	FMatchRules Rules;

	UPROPERTY(BlueprintReadOnly, Category="Match")
	TArray<int32> Redraws;

	// Public loadouts after character modifiers, never a future draw.
	TArray<FDiceBagConfig> PublicLoadouts;
	int32 Captures[2] = {};

	/** Boards[0] = 玩家，Boards[1] = 对手。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	TArray<FDiceBoardState> Boards;

	/** Pools[0] = 玩家骰池（左下），Pools[1] = 对手骰池（右上）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	TArray<FDicePoolState> Pools;

	/** 双方骰袋（骰型 → 剩余数量），索引 0 = 玩家 / 1 = 对手。角色牌下方的「携带骰子」列表用。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	TArray<FDiceBagState> Bags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match")
	TArray<FText> Log;
};
