// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceMiniGame/Types/DiceFaceWeightSet.h"
#include "DiceBagConfig.generated.h"

/**
 * 骰袋配置。对齐 GDD 5.1 / 16.2：
 *   FaceWeights —— 点数分布（每个骰型一组面权重）
 *   TypeCounts  —— 骰池数量，决定能抽到哪些骰型
 *   DrawCount   —— 每轮抽取数（不超过骰池总数）
 */
USTRUCT(BlueprintType)
struct FDiceBagConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag")
	TMap<EDiceType, FDiceFaceWeightSet> FaceWeights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag")
	TMap<EDiceType, int32> TypeCounts;

	/** 每轮抽取数，会被夹紧到骰池总数。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag", meta = (ClampMin = "1"))
	int32 DrawCount = 2;

	/** 骰池总数。 */
	int32 GetPoolSize() const
	{
		int32 Total = 0;
		for (const TPair<EDiceType, int32>& Pair : TypeCounts)
		{
			Total += FMath::Max(0, Pair.Value);
		}
		return Total;
	}

	/** 实际生效的抽取数（夹紧到骰池总数）。 */
	int32 GetEffectiveDrawCount() const
	{
		return FMath::Clamp(DrawCount, 0, GetPoolSize());
	}
};
