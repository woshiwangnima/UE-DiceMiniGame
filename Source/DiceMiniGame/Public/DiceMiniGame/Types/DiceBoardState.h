// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Types/DiceColumnState.h"
#include "DiceBoardState.generated.h"

/** 单侧棋盘。列数在竞技规则下固定 3（GDD 4.1）。 */
USTRUCT(BlueprintType)
struct FDiceBoardState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	TArray<FDiceColumnState> Columns;

	bool IsValidColumn(const int32 ColumnIndex) const
	{
		return Columns.IsValidIndex(ColumnIndex);
	}

	bool IsFull() const
	{
		if (Columns.Num() == 0)
		{
			return false;
		}
		for (const FDiceColumnState& Column : Columns)
		{
			if (!Column.IsFull())
			{
				return false;
			}
		}
		return true;
	}

	int32 GetColumnCount() const { return Columns.Num(); }
};
