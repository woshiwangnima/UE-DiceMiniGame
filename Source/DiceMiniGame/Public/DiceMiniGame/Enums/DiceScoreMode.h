// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceScoreMode.generated.h"

/** 计分模式。对齐 GDD 18.3「高列计分衰减」试验项。 */
UENUM(BlueprintType)
enum class EDiceScoreMode : uint8
{
	/** 列分 = Σ(点数 × 数量²) */
	Standard	UMETA(DisplayName = "标准 v×n²"),
	/** 列分 = Σ(点数 × 数量 × min(数量,3))，n≤3 时与 Standard 一致 */
	SoftCap		UMETA(DisplayName = "高列软上限 v×n×min(n,3)")
};
