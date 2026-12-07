// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceBoardShape.generated.h"

/**
 * 棋盘形状。对齐 GDD 4.1：格数 N ∈ {4, 9, 16}，列数 K = round(sqrt(N))，
 * 形状 = 把 N 拆成 K 个正整数（每列至少 1 格），忽略列顺序去重。
 */
USTRUCT(BlueprintType)
struct FDiceBoardShape
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Cells = 9;

	/** 每列高度，如 [4,3,2]。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	TArray<int32> ColumnHeights;

	int32 GetColumnCount() const { return ColumnHeights.Num(); }

	FDiceBoardShape() = default;
	FDiceBoardShape(const int32 InCells, const TArray<int32>& InHeights)
		: Cells(InCells), ColumnHeights(InHeights)
	{
	}
};
