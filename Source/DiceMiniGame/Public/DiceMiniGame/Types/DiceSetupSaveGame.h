// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceSetupSaveGame.generated.h"

/** 记住上次的骰袋配置（玩家 / 对手）+ 种子。 */
UCLASS()
class DICEMINIGAME_API UDiceSetupSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bags[0] = 玩家，Bags[1] = 对手。 */
	UPROPERTY()
	TArray<FDiceBagConfig> Bags;

	UPROPERTY()
	int32 MatchSeed = 20261207;

	/** 存档版本（配置结构变化时递增，读档时校验）。 */
	UPROPERTY()
	int32 Version = 1;

	static const TCHAR* GetSlotName() { return TEXT("DiceSetup"); }
	static constexpr int32 CurrentVersion = 2;
};
