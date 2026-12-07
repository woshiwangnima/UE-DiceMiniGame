#pragma once
#include "DiceMiniGame/Types/DiceMatchSnapshot.h"

namespace DiceAI
{
enum class EAction
{
	Wait,
	Select,
	Place,
	Redraw
};
struct FDecision
{
	EAction Action = EAction::Wait;
	int32 DieId = INDEX_NONE, Column = INDEX_NONE, Row = INDEX_NONE;
};
FDecision ImmediatePolicy(const FDiceMatchSnapshot &State); // Also the historical hard-policy benchmark.
FDecision Decide(const FDiceMatchSnapshot &State);
} // namespace DiceAI
