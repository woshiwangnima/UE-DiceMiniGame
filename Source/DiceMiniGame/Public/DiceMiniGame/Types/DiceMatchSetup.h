// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceAiLevel.h"
#include "DiceMiniGame/Enums/DiceGameModeType.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMatchSetup.generated.h"

/** 一局的对局设置（模式选择 + 开局设置两步的产物）。 */
USTRUCT(BlueprintType)
struct FDiceMatchSetup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	EDiceGameModeType GameMode = EDiceGameModeType::SinglePlayerAI;

	/** 双方选中的角色（角色目录里的索引）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 PlayerCharacterIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 OpponentCharacterIndex = 0;

	/** 棋盘总格数（4 / 9 / 16）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 PlayerCells = 9;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 OpponentCells = 9;

	/** 棋盘形状（列高）；空 = 用角色默认形状。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	TArray<int32> PlayerShape;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	TArray<int32> OpponentShape;

	/** 积分规则。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	EDiceScoreMode ScoreMode = EDiceScoreMode::Standard;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
	EDiceAiLevel AiLevel = EDiceAiLevel::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 MatchSeed = 20261207;
};
