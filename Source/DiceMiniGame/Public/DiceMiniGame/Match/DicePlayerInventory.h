#pragma once

#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceMiniGame/Types/DiceBagState.h"
#include "DiceMiniGame/Types/DicePoolState.h"

/** One player's match inventory. A round borrows dice; a placed roll is a value copy. */
class FDicePlayerInventory
{
public:
	FDicePlayerInventory(int32 InOwner, const FDiceBagConfig& InLoadout);
	void DrawRound(FRandomStream& Stream, int32& NextDieId);
	void ReturnRound();
	bool Select(int32 DieId);
	bool TakeSelected(FDiceRoll& OutRoll);
	void Cancel() { Pool.PendingDieId = INDEX_NONE; }
	const FDiceBagState& RemainingBag() const { return Remaining; }
	const FDicePoolState& DrawnPool() const { return Pool; }

private:
	FDiceBagConfig Loadout;
	FDiceBagState Remaining;
	FDicePoolState Pool;
};
