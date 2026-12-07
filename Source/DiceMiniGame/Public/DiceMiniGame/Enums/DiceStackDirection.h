// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceStackDirection.generated.h"

/** 堆叠方向。双方都从靠近石板中心的一侧开始堆叠（GDD 12.1）。 */
UENUM(BlueprintType)
enum class EDiceStackDirection : uint8
{
	/** 向上堆（对手棋盘在上方） */
	Up			UMETA(DisplayName = "向上堆"),
	/** 向下堆（玩家棋盘在下方） */
	Down		UMETA(DisplayName = "向下堆")
};
