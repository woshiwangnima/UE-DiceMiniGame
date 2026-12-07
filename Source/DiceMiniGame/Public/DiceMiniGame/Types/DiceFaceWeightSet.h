// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceFaceWeightSet.generated.h"

/**
 * 单个骰型的骰面权重。对齐 GDD 5.1「骰袋权重：按点数分别配置的面权重」。
 * Weights[0] 对应点数 1；数组长度应等于该骰型面数（D4 = 4 … D10 = 10），
 * 留空或全 0 时按均分处理（DiceBagLibrary 负责兜底）。
 */
USTRUCT(BlueprintType)
struct FDiceFaceWeightSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag")
	TArray<float> Weights;

	bool IsEmpty() const { return Weights.Num() == 0; }
};
