// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Match/DiceMatchStateMachine.h"
#include "Match/DiceAiPolicy.h"

#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/Logging/DiceLog.h"

void UDiceMatchStateMachine::StartMatch(
	const FDiceBagConfig& PlayerBag,
	const FDiceBagConfig& OpponentBag,
	const TArray<int32>& PlayerHeights,
	const TArray<int32>& OpponentHeights,
	const FMatchRules& InRules,
	const int32 InSeed)
{
	Snapshot = FDiceMatchSnapshot();
	Inventories.Reset(2);
	for (int32 Side : {0, 1})
	{
		FDiceBagConfig Bag = Side == 0 ? PlayerBag : OpponentBag;
		if (InRules.HasRole(Side, TEXT("cat"))) ++Bag.TypeCounts.FindOrAdd(EDiceType::D20);
		if (InRules.HasRole(Side, TEXT("oracle"))) ++Bag.DrawCount;
		Inventories.Emplace(Side, Bag);
		Snapshot.PublicLoadouts.Add(Bag);
		bMasonTriggered[Side] = false;
	}

	Seed = InSeed;
	DieIdCounter = 0;
	Round = 0;
	CurrentPicker = 0;
	WinnerIndex = INDEX_NONE;
	DestroyedCounts[0] = 0;
	DestroyedCounts[1] = 0;
	Snapshot.Rules = InRules;
	for (int32 Side : {0,1}) Snapshot.Redraws.Add(InRules.HasRole(Side, TEXT("gambler")) ? 3 : 0);
	Snapshot.Rules.MatchSeed = Seed;
	Snapshot.Boards.Add(UDiceScoreLibrary::MakeBoard(PlayerHeights.Num() > 0 ? PlayerHeights : TArray<int32>{ 3, 3, 3 }));
	Snapshot.Boards.Add(UDiceScoreLibrary::MakeBoard(OpponentHeights.Num() > 0 ? OpponentHeights : TArray<int32>{ 3, 3, 3 }));
	Snapshot.Pools.SetNum(2);
	Snapshot.Bags.SetNum(2);
	Snapshot.Log.Reset();

	Snapshot.Log.Add(FText::FromString(TEXT("对局开始")));

	UE_LOG(LogDice, Log, TEXT("对局开始：种子 %d，玩家棋盘 %d 列，对手棋盘 %d 列"),
		Seed, Snapshot.Boards[0].GetColumnCount(), Snapshot.Boards[1].GetColumnCount());

	// 先离开 End 状态，BeginRound 才会真正开始（否则第一轮会直接 return）
	SetPhase(EDicePhase::Roll);
	BeginRound();
}

void UDiceMatchStateMachine::BeginRound()
{
	if (CurrentPhase == EDicePhase::End)
	{
		return;
	}

	++Round;
	Snapshot.Round = Round;
	Snapshot.MaxRounds = FMath::Max(Snapshot.MaxRounds, Round);
	Snapshot.CurrentPicker = CurrentPicker;
	FRandomStream Stream(Seed + Round * 7919 + DieIdCounter);
	for (FDicePlayerInventory& Inventory : Inventories)
	{
		Inventory.DrawRound(Stream, DieIdCounter);
	}
	PublishInventories();

	UE_LOG(LogDice, Log, TEXT("第 %d 轮：P1 %d 枚 / P2 %d 枚"), Round, Snapshot.Pools.IsValidIndex(0) ? Snapshot.Pools[0].Num() : 0, Snapshot.Pools.IsValidIndex(1) ? Snapshot.Pools[1].Num() : 0);
	SetPhase(EDicePhase::Roll);
	Snapshot.Log.Add(FText::FromString(FString::Printf(TEXT("第 %d 轮：P1 掷出 %d 枚 / P2 掷出 %d 枚"),
		Round,
		Snapshot.Pools.IsValidIndex(0) ? Snapshot.Pools[0].Num() : 0,
		Snapshot.Pools.IsValidIndex(1) ? Snapshot.Pools[1].Num() : 0)));

	Broadcast();
	OnRoundStarted.Broadcast(Snapshot.Pools);
}

void UDiceMatchStateMachine::NotifyRollPresentationFinished()
{
	if (CurrentPhase != EDicePhase::Roll)
	{
		return;
	}

	SetPhase(EDicePhase::Draft);
	Broadcast();
}

int32 UDiceMatchStateMachine::GetPendingDieId() const
{
	return CurrentPhase == EDicePhase::Place ? Inventories[CurrentPicker].DrawnPool().PendingDieId : INDEX_NONE;
}

bool UDiceMatchStateMachine::PickDie(const int32 PoolOwner, const int32 DieId)
{
	if ((CurrentPhase != EDicePhase::Draft && CurrentPhase != EDicePhase::Place) || PoolOwner != CurrentPicker) return false;
	if (!Inventories[CurrentPicker].Select(DieId)) return false;
	SetPhase(EDicePhase::Place);
	Broadcast();
	return true;
}

void UDiceMatchStateMachine::CancelSelection()
{
	if (GetPendingDieId() == INDEX_NONE) return;
	Inventories[CurrentPicker].Cancel();
	SetPhase(EDicePhase::Draft);
	Broadcast();
}

bool UDiceMatchStateMachine::Redraw(int32 Side)
{
	if (Side != CurrentPicker || (CurrentPhase != EDicePhase::Draft && CurrentPhase != EDicePhase::Place) || !Snapshot.Redraws.IsValidIndex(Side) || Snapshot.Redraws[Side] <= 0) return false;
	--Snapshot.Redraws[Side];
	FRandomStream Stream(Seed + Round * 7919 + DieIdCounter);
	Inventories[Side].DrawRound(Stream, DieIdCounter);
	SetPhase(EDicePhase::Roll);
	Broadcast();
	OnRedrawPresentation.Broadcast(Snapshot.Pools, Side);
	return true;
}

bool UDiceMatchStateMachine::PlaceAt(const int32 Column, int32 RequestedRow)
{
	if (CurrentPhase != EDicePhase::Place)
	{
		return false;
	}
	const int32 Owner = CurrentPicker;
	const FDicePoolState& Pool = Inventories[Owner].DrawnPool();
	const FDiceRoll* Selected = Pool.FindDie(Pool.PendingDieId);
	if (!Selected) return false;

	FDiceBoardState& Board = Snapshot.Boards[Owner];
	if (!Board.IsValidColumn(Column))
	{
		return false;
	}

	const int32 TargetBoardIndex = GetOtherSide(Owner);
	const FDicePlacementEffect Effect = UDiceScoreLibrary::EvaluatePlacement(Board, Snapshot.Boards[TargetBoardIndex], Column, *Selected, Snapshot.Rules, RequestedRow);
	const int32 Row = Effect.LandingRow;
	if (Row == INDEX_NONE)
	{
		return false;
	}

	FDiceRoll Die;
	if (!Inventories[Owner].TakeSelected(Die)) return false;
	// ---- 落子 ----
	FDiceColumnState& OwnColumn = Board.Columns[Column];
	OwnColumn.PreserveRows();
	Die.BoardRow = Row;
	Die.bImmovable = Snapshot.Rules.HasRole(Owner, TEXT("cat"));
	OwnColumn.Dice.Add(Die);
	OwnColumn.Dice.Sort([](const FDiceRoll& A, const FDiceRoll& B){ return A.BoardRow < B.BoardRow; });
	if (!bMasonTriggered[Owner] && Snapshot.Rules.HasRole(Owner, TEXT("mason")) && !Board.Columns.ContainsByPredicate([](const FDiceColumnState& C){ return C.Dice.IsEmpty(); }))
	{
		FDiceRoll* Best = nullptr;
		for (auto& C : Board.Columns) for (auto& D : C.Dice) if (!Best || D.Face > Best->Face) Best = &D;
		Best->bIndestructible = Best->bImmovable = true;
		bMasonTriggered[Owner] = true;
	}

	// ---- 摧毁（同列、同点数、对手；尊重底部免疫）----
	const TArray<int32>& Destroyed = Effect.DestroyedRows;
	if (Snapshot.Boards.IsValidIndex(TargetBoardIndex))
	{
		FDiceBoardState& TargetBoard = Snapshot.Boards[TargetBoardIndex];
		if (TargetBoard.IsValidColumn(Column))
		{
			FDiceColumnState& TargetColumn = TargetBoard.Columns[Column];
			TargetColumn.PreserveRows();

			// 从后往前删，避免索引位移
			for (int32 Index = Destroyed.Num() - 1; Index >= 0; --Index)
			{
				TargetColumn.Dice.RemoveAt(Destroyed[Index]);
			}
			DestroyedCounts[Owner] += Destroyed.Num();
			Snapshot.Captures[Owner] = DestroyedCounts[Owner];

			if (Snapshot.Rules.bAutoAlignAfterDestroy)
			{
				TargetColumn.Compact();
			}
		}
	}

	UE_LOG(LogDice, Log, TEXT("P%d 放 %s 到第 %d 列（摧毁 %d 枚）"), Owner + 1, *UDiceTypeLibrary::MakeDiceLabel(Die.Type, Die.Face).ToString(), Column + 1, Destroyed.Num());
	Snapshot.Log.Add(FText::FromString(FString::Printf(
		TEXT("P%d 把 %s 放进第 %d 列（己方 %+d，对方 %+d）"),
		Owner + 1,
		*UDiceTypeLibrary::MakeDiceLabel(Die.Type, Die.Face).ToString(),
		Column + 1, Effect.OwnDelta, Effect.OpponentDelta)));
	if (Destroyed.Num() > 0)
	{
		Snapshot.Log.Add(FText::FromString(FString::Printf(TEXT("　摧毁 P%d 第 %d 列 %d 枚"), TargetBoardIndex + 1, Column + 1, Destroyed.Num())));
	}

	CurrentPicker = GetOtherSide(Owner);
	if (CurrentPicker == 1)
	{
		SetPhase(EDicePhase::Draft);
		Broadcast();
		return true;
	}

	// ---- 本轮结算 ----
	SetPhase(EDicePhase::Resolve);
	for (FDicePlayerInventory& Inventory : Inventories)
	{
		Inventory.ReturnRound();
	}
	const int32 P1Score = UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[0], Snapshot.Rules.ScoreMode);
	const int32 P2Score = UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[1], Snapshot.Rules.ScoreMode);
	Snapshot.Log.Add(FText::FromString(FString::Printf(TEXT("第 %d 轮结束：P1 %d 分 / P2 %d 分"), Round, P1Score, P2Score)));

	// ---- 终局判定：任意一方填满 ----
	const bool bP1Full = Snapshot.Boards.IsValidIndex(0) && Snapshot.Boards[0].IsFull();
	const bool bP2Full = Snapshot.Boards.IsValidIndex(1) && Snapshot.Boards[1].IsFull();
	if (bP1Full || bP2Full)
	{
		FinishMatch(FText::FromString(bP1Full && bP2Full ? TEXT("双方同时填满") : (bP1Full ? TEXT("玩家先填满") : TEXT("对手先填满"))));
		return true;
	}

	// 双方各放一枚后补抽，保持交替顺序。
	BeginRound();
	return true;
}

bool UDiceMatchStateMachine::HasLegalPlacement() const
{
	return CurrentPhase == EDicePhase::Place && !Snapshot.Boards[CurrentPicker].IsFull();
}

int32 UDiceMatchStateMachine::GetPlacingSide() const
{
	return CurrentPhase == EDicePhase::Place ? CurrentPicker : INDEX_NONE;
}

void UDiceMatchStateMachine::PublishInventories()
{
	Snapshot.Bags.SetNum(Inventories.Num());
	Snapshot.Pools.SetNum(Inventories.Num());
	for (int32 Side = 0; Side < Inventories.Num(); ++Side)
	{
		Snapshot.Bags[Side] = Inventories[Side].RemainingBag();
		Snapshot.Pools[Side] = Inventories[Side].DrawnPool();
	}
}

void UDiceMatchStateMachine::SetPhase(const EDicePhase Phase)
{
	CurrentPhase = Phase;
	Snapshot.Phase = Phase;
}

void UDiceMatchStateMachine::Broadcast()
{
	Snapshot.CurrentPicker = CurrentPicker;
	PublishInventories();
	OnSnapshotChanged.Broadcast(Snapshot);
}

void UDiceMatchStateMachine::FinishMatch(const FText& Reason)
{
	SetPhase(EDicePhase::End);

	const int32 Score0 = Snapshot.Boards.IsValidIndex(0) ? UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[0], Snapshot.Rules.ScoreMode) : 0;
	const int32 Score1 = Snapshot.Boards.IsValidIndex(1) ? UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[1], Snapshot.Rules.ScoreMode) : 0;

	int32 Winner = INDEX_NONE;
	if (Score0 != Score1)
	{
		Winner = Score0 > Score1 ? 0 : 1;
	}
	else
	{
		// 平局：先比单列最高分，再比摧毁数
		auto MaxColumn = [this](const int32 Side) -> int32
		{
			int32 Best = 0;
			if (Snapshot.Boards.IsValidIndex(Side))
			{
				for (const int32 ColumnScore : UDiceScoreLibrary::ScoreColumnBreakdown(Snapshot.Boards[Side], Snapshot.Rules.ScoreMode))
				{
					Best = FMath::Max(Best, ColumnScore);
				}
			}
			return Best;
		};
		const int32 Max0 = MaxColumn(0);
		const int32 Max1 = MaxColumn(1);
		if (Max0 != Max1)
		{
			Winner = Max0 > Max1 ? 0 : 1;
		}
		else if (DestroyedCounts[0] != DestroyedCounts[1])
		{
			Winner = DestroyedCounts[0] > DestroyedCounts[1] ? 0 : 1;
		}
	}

	WinnerIndex = Winner;
	Snapshot.Log.Add(FText::FromString(FString::Printf(TEXT("终局（%s）：P1 %d 分 / P2 %d 分"), *Reason.ToString(), Score0, Score1)));

	if (Winner == INDEX_NONE)
	{
		Snapshot.Log.Add(FText::FromString(TEXT("平局")));
	}
	else
	{
		Snapshot.Log.Add(FText::FromString(FString::Printf(TEXT("P%d 获胜"), Winner + 1)));
	}

	UE_LOG(LogDice, Log, TEXT("终局：%s，胜者 %d"), *Reason.ToString(), Winner);
	Broadcast();
	OnMatchFinished.Broadcast(Winner, Reason);
}

int32 UDiceMatchStateMachine::AiChoosePoolDie(int32& OutDieId) const
{
	OutDieId = CurrentPhase == EDicePhase::Draft ? DiceAI::Decide(Snapshot).DieId : INDEX_NONE;
	return OutDieId == INDEX_NONE ? INDEX_NONE : CurrentPicker;
}

int32 UDiceMatchStateMachine::AiChooseColumn() const
{
	return CurrentPhase == EDicePhase::Place ? DiceAI::Decide(Snapshot).Column : INDEX_NONE;
}
