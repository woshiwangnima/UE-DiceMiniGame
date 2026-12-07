// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DicePhase.generated.h"

/** 单轮阶段。对齐 GDD 3：掷骰 → 选骰 → 放置 → 结算。 */
UENUM(BlueprintType)
enum class EDicePhase : uint8
{
	Roll		UMETA(DisplayName = "掷骰"),
	Draft		UMETA(DisplayName = "选骰"),
	Place		UMETA(DisplayName = "放置"),
	Resolve		UMETA(DisplayName = "结算"),
	End			UMETA(DisplayName = "终局")
};
