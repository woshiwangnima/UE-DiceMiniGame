#include "DiceMiniGame/Match/DicePlayerInventory.h"
#include "DiceMiniGame/Libraries/DiceRollLibrary.h"

FDicePlayerInventory::FDicePlayerInventory(int32 InOwner, const FDiceBagConfig& InLoadout)
	: Loadout(InLoadout)
{
	Pool.OwnerIndex = InOwner;
	ReturnRound();
}

void FDicePlayerInventory::DrawRound(FRandomStream& Stream, int32& NextDieId)
{
	Pool = UDiceRollLibrary::RollPool(Loadout, Pool.OwnerIndex, Stream, NextDieId);
	Remaining.TypeCounts = Loadout.TypeCounts;
	for (const FDiceRoll& Die : Pool.Dice)
	{
		--Remaining.TypeCounts.FindChecked(Die.Type);
	}
}

void FDicePlayerInventory::ReturnRound()
{
	Remaining.TypeCounts = Loadout.TypeCounts;
	Pool.Dice.Reset();
	Cancel();
}

bool FDicePlayerInventory::Select(int32 DieId)
{
	if (!Pool.FindDie(DieId)) return false;
	Pool.PendingDieId = DieId;
	return true;
}

bool FDicePlayerInventory::TakeSelected(FDiceRoll& OutRoll)
{
	const int32 Index = Pool.Dice.IndexOfByPredicate([this](const FDiceRoll& Die) { return Die.DieId == Pool.PendingDieId; });
	if (Index == INDEX_NONE) return false;
	OutRoll = Pool.Dice[Index];
	Pool.Dice.RemoveAt(Index);
	Cancel();
	return true;
}

