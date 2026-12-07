// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Libraries/DiceShapeLibrary.h"

int32 UDiceShapeLibrary::GetColumnCountForCells(const int32 Cells)
{
	return FMath::Max(1, FMath::RoundToInt(FMath::Sqrt(static_cast<float>(FMath::Max(1, Cells)))));
}

TArray<int32> UDiceShapeLibrary::GetSupportedCellCounts()
{
	return { 4, 9, 16 };
}

TArray<FDiceBoardShape> UDiceShapeLibrary::GenerateShapes(const int32 Cells)
{
	TArray<FDiceBoardShape> Shapes;

	const int32 TotalCells = FMath::Max(1, Cells);
	const int32 ColumnCount = GetColumnCountForCells(TotalCells);

	// 非递增拆分：每列高度 ≤ 前一列，避免生成同一形状的排列
	TArray<int32> Parts;
	TArray<int32> Counts;

	TFunction<void(int32, int32, int32)> Recurse = [&](const int32 Remaining, const int32 Index, const int32 MaxPart)
	{
		if (Index == ColumnCount - 1)
		{
			if (Remaining >= 1 && Remaining <= MaxPart)
			{
				TArray<int32> Heights = Parts;
				Heights.Add(Remaining);
				Shapes.Emplace(TotalCells, Heights);
			}
			return;
		}

		const int32 RestCount = ColumnCount - 1 - Index;
		for (int32 Part = FMath::Min(MaxPart, Remaining); Part >= 1; --Part)
		{
			const int32 Left = Remaining - Part;
			// 剩下的每份至少 1、至多 Part
			if (Left < RestCount || Left > RestCount * Part)
			{
				continue;
			}
			Parts.Add(Part);
			Recurse(Left, Index + 1, Part);
			Parts.Pop();
		}
	};

	if (TotalCells >= ColumnCount)
	{
		Recurse(TotalCells, 0, TotalCells - (ColumnCount - 1));
	}

	// 从均衡到极端：离散度 = 最高列 - 最低列，升序；同离散度按高度降序稳定排列
	Shapes.Sort([](const FDiceBoardShape& A, const FDiceBoardShape& B)
	{
		const int32 SpreadA = A.ColumnHeights.Num() > 0 ? (A.ColumnHeights[0] - A.ColumnHeights.Last()) : 0;
		const int32 SpreadB = B.ColumnHeights.Num() > 0 ? (B.ColumnHeights[0] - B.ColumnHeights.Last()) : 0;
		if (SpreadA != SpreadB)
		{
			return SpreadA < SpreadB;
		}
		return A.ColumnHeights.Num() > 0 && B.ColumnHeights.Num() > 0
			? A.ColumnHeights[0] < B.ColumnHeights[0]
			: A.ColumnHeights.Num() < B.ColumnHeights.Num();
	});

	return Shapes;
}

FDiceBoardShape UDiceShapeLibrary::MakeShape(const TArray<int32>& ColumnHeights)
{
	FDiceBoardShape Shape;
	int32 Total = 0;
	for (const int32 Height : ColumnHeights)
	{
		const int32 Clamped = FMath::Max(1, Height);
		Shape.ColumnHeights.Add(Clamped);
		Total += Clamped;
	}
	Shape.Cells = Total;
	return Shape;
}
