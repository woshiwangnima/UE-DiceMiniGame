// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceBagState.generated.h"

/**
 * 骰袋状态（只读快照）：骰型 → 剩余数量。
 *
 * 和 FDiceBagConfig 的区别：那个是「配置」（带面权重、抽取数），这个是
 * HUD 画「携带骰子」列表需要的最小信息，避免把规则数据搬进 UI。
 */
USTRUCT(BlueprintType)
struct FDiceBagState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bag")
	TMap<EDiceType, int32> TypeCounts;

	int32 GetTotal() const
	{
		int32 Total = 0;
		for (const TPair<EDiceType, int32>& Pair : TypeCounts)
		{
			Total += FMath::Max(0, Pair.Value);
		}
		return Total;
	}

	bool IsEmpty() const { return GetTotal() <= 0; }

	/** 取某骰型数量（没有就是 0）。 */
	int32 GetCount(const EDiceType Type) const
	{
		const int32* Found = TypeCounts.Find(Type);
		return Found ? FMath::Max(0, *Found) : 0;
	}

	void Add(const EDiceType Type, const int32 Count)
	{
		if (Count > 0)
		{
			TypeCounts.FindOrAdd(Type) += Count;
		}
	}
};
