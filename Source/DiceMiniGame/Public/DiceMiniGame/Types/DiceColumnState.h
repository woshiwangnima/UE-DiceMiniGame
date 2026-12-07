// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Types/DiceRoll.h"
#include "DiceColumnState.generated.h"

/** 单列状态。Dice[0] 为第 1 行（最靠近石板中心的一侧），向上递增。 */
USTRUCT(BlueprintType)
struct FDiceColumnState
{
	GENERATED_BODY()

	/** 列高（4/9/16 格形状下 1–13，竞技形状建议 ≤5）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Height = 3;

	/** 已落下的骰子，从底到上（紧凑存储）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	TArray<FDiceRoll> Dice;

	bool IsFull() const { return Dice.Num() >= Height; }
	int32 Num() const { return Dice.Num(); }

	int32 RowAt(int32 Index) const { return Dice[Index].BoardRow == INDEX_NONE ? Index : Dice[Index].BoardRow; }
	int32 IndexAtRow(int32 Row) const
	{
		for (int32 I = 0; I < Dice.Num(); ++I) if (RowAt(I) == Row) return I;
		return INDEX_NONE;
	}
	int32 GetTopRow() const
	{
		for (int32 R = 0; R < Height; ++R) if (IndexAtRow(R) == INDEX_NONE) return R;
		return INDEX_NONE;
	}
	void PreserveRows()
	{
		for (int32 I = 0; I < Dice.Num(); ++I) Dice[I].BoardRow = RowAt(I);
	}
	void Compact()
	{
		PreserveRows();
		for (FDiceRoll& Die : Dice)
		{
			if (Die.bImmovable) continue;
			for (int32 R = 0; R < Die.BoardRow; ++R)
			{
				if (IndexAtRow(R) == INDEX_NONE) { Die.BoardRow = R; break; }
			}
		}
		Dice.Sort([](const FDiceRoll& A, const FDiceRoll& B){ return A.BoardRow < B.BoardRow; });
	}
};
