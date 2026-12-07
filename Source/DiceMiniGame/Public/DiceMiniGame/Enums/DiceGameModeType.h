// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceGameModeType.generated.h"

/** 挑战模式。 */
UENUM(BlueprintType)
enum class EDiceGameModeType : uint8
{
	/** 单人 vs AI。 */
	SinglePlayerAI	UMETA(DisplayName = "单人 AI"),
	/** 双人同屏（热座）。 */
	LocalCoop		UMETA(DisplayName = "双人同屏"),
	/** 局域网联机（预留，当前版本未实现）。 */
	LAN				UMETA(DisplayName = "局域网联机")
};
