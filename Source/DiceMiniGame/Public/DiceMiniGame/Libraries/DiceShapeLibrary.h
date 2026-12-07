// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DiceMiniGame/Types/DiceBoardShape.h"
#include "DiceShapeLibrary.generated.h"

/** 棋盘形状生成器。对齐 GDD 4.1 / 9.1 / 16.2。 */
UCLASS()
class DICEMINIGAME_API UDiceShapeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 格数对应的列数 K = round(sqrt(N))：4→2、9→3、16→4。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Shape")
	static int32 GetColumnCountForCells(int32 Cells);

	/** 支持/推荐的格数。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Shape")
	static TArray<int32> GetSupportedCellCounts();

	/**
	 * 生成所有合法形状：把 Cells 拆成 K 个正整数，每列 ≥ 1 格，忽略列顺序去重，
	 * 结果按「从均衡到极端」排序（离散度小的在前）。
	 */
	UFUNCTION(BlueprintCallable, Category = "Dice|Shape")
	static TArray<FDiceBoardShape> GenerateShapes(int32 Cells);

	/** 按列高直接构造形状（会夹紧到 ≥1 并计算格数）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Shape")
	static FDiceBoardShape MakeShape(const TArray<int32>& ColumnHeights);
};
