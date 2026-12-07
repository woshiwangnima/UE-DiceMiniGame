// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Presentation/DiceRollDirector.h"

#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

void UDiceRollDirector::InitDefaultBags()
{
	Bags.Reset();
	Bags.Add(UDiceRollLibrary::MakeDefaultBag());
	Bags.Add(UDiceRollLibrary::MakeDefaultBag());
}

void UDiceRollDirector::StartMatch(const int32 Seed)
{
	MatchSeed = Seed;
	DieIdCounter = 0;
	if (Bags.Num() < 2)
	{
		InitDefaultBags();
	}
}

TArray<FDicePoolState> UDiceRollDirector::RollNewRound()
{
	if (Bags.Num() < 2)
	{
		InitDefaultBags();
	}

	// 每轮用「对局种子 + 已掷骰数」派生，保证可复现又不重复
	const int32 RoundSeed = MatchSeed + DieIdCounter * 7919;
	return UDiceRollLibrary::RollBothPools(Bags[0], Bags[1], RoundSeed, DieIdCounter);
}

TArray<FDicePoolState> UDiceRollDirector::PeekRound(const int32 Seed) const
{
	int32 LocalCounter = DieIdCounter;
	const FDiceBagConfig Bag0 = Bags.IsValidIndex(0) ? Bags[0] : UDiceRollLibrary::MakeDefaultBag();
	const FDiceBagConfig Bag1 = Bags.IsValidIndex(1) ? Bags[1] : UDiceRollLibrary::MakeDefaultBag();
	return UDiceRollLibrary::RollBothPools(Bag0, Bag1, MatchSeed + Seed, LocalCounter);
}
