// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"

int32 UDiceScoreLibrary::ScoreColumn(const TArray<FDiceRoll>& Dice, const EDiceScoreMode Mode)
{
	// 按点数聚合成 Map<点数, 数量>，再 Σ(v × n²)（或软上限模式）
	TMap<int32, int32> Counts;
	Counts.Reserve(Dice.Num());
	for (const FDiceRoll& Die : Dice)
	{
		Counts.FindOrAdd(Die.Face)++;
	}

	int32 Total = 0;
	for (const TPair<int32, int32>& Pair : Counts)
	{
		const int32 Face = Pair.Key;
		const int32 Count = Pair.Value;
		const int32 Multiplier = (Mode == EDiceScoreMode::SoftCap)
			? Count * FMath::Min(Count, 3)
			: Count * Count;
		Total += Face * Multiplier;
	}
	return Total;
}

int32 UDiceScoreLibrary::ScoreColumnAt(const FDiceBoardState& Board, const int32 ColumnIndex, const EDiceScoreMode Mode)
{
	if (!Board.IsValidColumn(ColumnIndex))
	{
		return 0;
	}
	return ScoreColumn(Board.Columns[ColumnIndex].Dice, Mode);
}

TArray<int32> UDiceScoreLibrary::ScoreColumnBreakdown(const FDiceBoardState& Board, const EDiceScoreMode Mode)
{
	TArray<int32> Scores;
	Scores.Reserve(Board.Columns.Num());
	for (int32 Index = 0; Index < Board.Columns.Num(); ++Index)
	{
		Scores.Add(ScoreColumnAt(Board, Index, Mode));
	}
	return Scores;
}

int32 UDiceScoreLibrary::ScoreBoard(const FDiceBoardState& Board, const EDiceScoreMode Mode)
{
	int32 Total = 0;
	for (const FDiceColumnState& Column : Board.Columns)
	{
		Total += ScoreColumn(Column.Dice, Mode);
	}
	return Total;
}

FDicePlacementEffect UDiceScoreLibrary::EvaluatePlacement(const FDiceBoardState& Own, const FDiceBoardState& Opponent, int32 Column, const FDiceRoll& Die, const FMatchRules& Rules, int32 RequestedRow)
{
	FDicePlacementEffect Effect;
	Effect.LandingRow = RequestedRow == INDEX_NONE ? FindLowestEmptyRow(Own, Column) : RequestedRow;
	if (!IsLegalPlacement(Own, Column, Effect.LandingRow, Rules.bFreePlacement || Rules.HasRole(Die.OwnerIndex, TEXT("cat")))) Effect.LandingRow = INDEX_NONE;
	if (Effect.LandingRow == INDEX_NONE) return Effect;

	TArray<FDiceRoll> After = Own.Columns[Column].Dice;
	After.Add(Die);
	Effect.OwnDelta = ScoreColumn(After, Rules.ScoreMode) - ScoreColumnAt(Own, Column, Rules.ScoreMode);
	if (!Opponent.IsValidColumn(Column)) return Effect;

	After = Opponent.Columns[Column].Dice;
	Effect.DestroyedRows = GetDestroyedDiceIndices(Opponent, Column, Die.Face, Rules.bBottomImmune);
	for (int32 I = 0; I < After.Num(); ++I)
	{
		if (After[I].Face == Die.Face && !Effect.DestroyedRows.Contains(I)) Effect.ImmuneRow = Opponent.Columns[Column].RowAt(I);
	}
	for (int32 I = Effect.DestroyedRows.Num() - 1; I >= 0; --I) After.RemoveAt(Effect.DestroyedRows[I]);
	Effect.OpponentDelta = ScoreColumn(After, Rules.ScoreMode) - ScoreColumnAt(Opponent, Column, Rules.ScoreMode);
	return Effect;
}

FDiceBoardState UDiceScoreLibrary::MakeBoard(const TArray<int32>& ColumnHeights)
{
	FDiceBoardState Board;
	Board.Columns.Reserve(ColumnHeights.Num());
	for (const int32 Height : ColumnHeights)
	{
		FDiceColumnState Column;
		Column.Height = FMath::Max(1, Height);
		Board.Columns.Add(Column);
	}
	return Board;
}

int32 UDiceScoreLibrary::FindLowestEmptyRow(const FDiceBoardState& Board, const int32 ColumnIndex)
{
	if (!Board.IsValidColumn(ColumnIndex))
	{
		return INDEX_NONE;
	}
	return Board.Columns[ColumnIndex].GetTopRow();
}

bool UDiceScoreLibrary::IsLegalPlacement(const FDiceBoardState& Board, const int32 ColumnIndex, const int32 Row, const bool bFreePlacement)
{
	if (!Board.IsValidColumn(ColumnIndex))
	{
		return false;
	}

	const FDiceColumnState& Column = Board.Columns[ColumnIndex];
	if (Row < 0 || Row >= Column.Height)
	{
		return false;
	}

	if (bFreePlacement)
	{
		// 自由放置：可以悬空，但不能插进已填区间的中间
		return Column.IndexAtRow(Row) == INDEX_NONE;
	}

	return Row == Column.GetTopRow();
}

TArray<int32> UDiceScoreLibrary::GetDestroyedDiceIndices(const FDiceBoardState& OpponentBoard, const int32 ColumnIndex, const int32 Face, const bool bRespectBottomImmune)
{
	TArray<int32> Destroyed;
	if (!OpponentBoard.IsValidColumn(ColumnIndex))
	{
		return Destroyed;
	}

	const FDiceColumnState& Column = OpponentBoard.Columns[ColumnIndex];
	for (int32 Index = 0; Index < Column.Dice.Num(); ++Index)
	{
		const FDiceRoll& Die = Column.Dice[Index];
		if (Die.Face != Face)
		{
			continue;
		}
		// 底部免疫：每列最低的一枚不会被摧毁
		if (Die.bIndestructible || (bRespectBottomImmune && Column.RowAt(Index) == 0))
		{
			continue;
		}
		Destroyed.Add(Index);
	}
	return Destroyed;
}

int32 UDiceScoreLibrary::CountDestroyedDice(const FDiceBoardState& OpponentBoard, const int32 ColumnIndex, const int32 Face, const bool bRespectBottomImmune)
{
	return GetDestroyedDiceIndices(OpponentBoard, ColumnIndex, Face, bRespectBottomImmune).Num();
}

FString UDiceScoreLibrary::MakeShapeLabel(const TArray<int32>& ColumnHeights)
{
	TArray<FString> Parts;
	Parts.Reserve(ColumnHeights.Num());
	for (const int32 Height : ColumnHeights)
	{
		Parts.Add(FString::FromInt(Height));
	}
	return FString::Printf(TEXT("[%s]"), *FString::Join(Parts, TEXT(",")));
}

int32 UDiceScoreLibrary::GetShapeCellCount(const TArray<int32>& ColumnHeights)
{
	int32 Total = 0;
	for (const int32 Height : ColumnHeights)
	{
		Total += Height;
	}
	return Total;
}

FText UDiceScoreLibrary::GetPhaseLabel(const EDicePhase Phase)
{
	switch (Phase)
	{
	case EDicePhase::Roll:		return FText::FromString(TEXT("掷骰"));
	case EDicePhase::Draft:		return FText::FromString(TEXT("选骰"));
	case EDicePhase::Place:		return FText::FromString(TEXT("放置"));
	case EDicePhase::Resolve:	return FText::FromString(TEXT("结算"));
	case EDicePhase::End:		return FText::FromString(TEXT("终局"));
	default:					return FText::GetEmpty();
	}
}
