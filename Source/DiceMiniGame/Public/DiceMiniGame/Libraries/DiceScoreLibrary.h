// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DiceMiniGame/Enums/DicePhase.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMiniGame/Types/DiceBoardState.h"
#include "DiceMiniGame/Types/DiceColumnState.h"
#include "DiceMiniGame/Types/DiceRoll.h"
#include "DiceMiniGame/Types/MatchRules.h"
#include "DiceScoreLibrary.generated.h"

struct FDicePlacementEffect
{
	int32 LandingRow = INDEX_NONE;
	int32 ImmuneRow = INDEX_NONE;
	TArray<int32> DestroyedRows;
	int32 OwnDelta = 0;
	int32 OpponentDelta = 0;
};

/**
 * 棋盘与计分规则。对齐 GDD 16.1 的 UScoreService / 16.2「规则禁止散落在 UI 或 Actor 中」。
 * 全部是无状态纯函数：UI、AI、对局状态机都调这里，保证只有一份实现。
 */
UCLASS()
class DICEMINIGAME_API UDiceScoreLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---------------- 计分 ----------------

	/** 列分 = Σ(点数 × 数量²)；SoftCap 模式为 Σ(点数 × 数量 × min(数量, 3))。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Score")
	static int32 ScoreColumn(const TArray<FDiceRoll>& Dice, EDiceScoreMode Mode = EDiceScoreMode::Standard);

	/** 第 ColumnIndex 列的列分。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Score")
	static int32 ScoreColumnAt(const FDiceBoardState& Board, int32 ColumnIndex, EDiceScoreMode Mode = EDiceScoreMode::Standard);

	/** 逐列列分（顺序与列一致，方便 HUD 对照显示）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Score")
	static TArray<int32> ScoreColumnBreakdown(const FDiceBoardState& Board, EDiceScoreMode Mode = EDiceScoreMode::Standard);

	/** 棋盘总分。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Score")
	static int32 ScoreBoard(const FDiceBoardState& Board, EDiceScoreMode Mode = EDiceScoreMode::Standard);

	static FDicePlacementEffect EvaluatePlacement(const FDiceBoardState& Own, const FDiceBoardState& Opponent, int32 Column, const FDiceRoll& Die, const FMatchRules& Rules, int32 RequestedRow = INDEX_NONE);

	// ---------------- 棋盘 ----------------

	/** 按列高数组创建空棋盘，如 [4,3,2]。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Board")
	static FDiceBoardState MakeBoard(const TArray<int32>& ColumnHeights);

	/** 该列最低空格的行号（0 基）；-1 表示已满。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Board")
	static int32 FindLowestEmptyRow(const FDiceBoardState& Board, int32 ColumnIndex);

	/** 落点是否合法：默认只能落列（Row 必须是该列最低空格），自由放置可指定任意空置格。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Board")
	static bool IsLegalPlacement(const FDiceBoardState& Board, int32 ColumnIndex, int32 Row, bool bFreePlacement);

	/** 落子后会被摧毁的对手骰子索引（同列同点数；底部免疫可抵挡每列最低一枚）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Board")
	static TArray<int32> GetDestroyedDiceIndices(const FDiceBoardState& OpponentBoard, int32 ColumnIndex, int32 Face, bool bRespectBottomImmune = true);

	/** 只关心摧毁数量时用这个。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Board")
	static int32 CountDestroyedDice(const FDiceBoardState& OpponentBoard, int32 ColumnIndex, int32 Face, bool bRespectBottomImmune = true);

	// ---------------- 格式化 ----------------

	/** 形状标签，如 "[4,3,2]"。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Format")
	static FString MakeShapeLabel(const TArray<int32>& ColumnHeights);

	/** 形状总格数。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Format")
	static int32 GetShapeCellCount(const TArray<int32>& ColumnHeights);

	/** 阶段显示名。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Format")
	static FText GetPhaseLabel(EDicePhase Phase);
};
