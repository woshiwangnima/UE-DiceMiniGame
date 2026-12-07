#include "Match/DiceAiPolicy.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"

namespace DiceAI
{
FDecision HardPolicy(const FDiceMatchSnapshot &S);
FDecision Decide(const FDiceMatchSnapshot &S)
{
	return S.Rules.AiLevel == EDiceAiLevel::Hard ? HardPolicy(S) : ImmediatePolicy(S);
}
namespace
{
// Stateless selector/sequence nodes: one synchronous tick yields at most one command.
using FNode = TFunctionRef<bool()>;
bool Sequence(FNode Guard, FNode Task)
{
	return Guard() && Task();
}
bool Selector(FNode First, FNode Second, FNode Last)
{
	return First() || Second() || Last();
}

#if WITH_DEV_AUTOMATION_TESTS
// Kept only as a fixed opponent for the paired-seed regression test.
float ReplyChance(const FDiceMatchSnapshot &S, int32 Side, int32 Face)
{
	const int32 Other = 1 - Side;
	if (Side == 0) // The second player will use the already visible pool.
		return S.Pools[Other].Dice.ContainsByPredicate([Face](const FDiceRoll &D) { return D.Face == Face; }) ? 1.f
																											  : 0.f;
	// Across a refill the future pool is unknown. Use a uniform-face risk estimate.
	float Expected = 0.f;
	int32 Total = 0;
	auto Add = [&](EDiceType Type, int32 Count) {
		const int32 Sides = DiceType::GetSides(Type);
		Total += Count;
		if (Sides >= Face && Sides > 0)
			Expected += float(Count) / Sides;
	};
	if (S.Bags.IsValidIndex(Other))
		for (const auto &Pair : S.Bags[Other].TypeCounts)
			Add(Pair.Key, Pair.Value);
	for (const auto &D : S.Pools[Other].Dice)
		Add(D.Type, 1);
	return Total ? 1.f - FMath::Pow(1.f - Expected / Total, S.Pools[Other].Num() + 1) : 0.f;
}
#endif
} // namespace
FDecision ImmediatePolicy(const FDiceMatchSnapshot &S)
{
	FDecision Best;
	const int32 Side = S.CurrentPicker;
	if ((S.Phase != EDicePhase::Draft && S.Phase != EDicePhase::Place) || !S.Pools.IsValidIndex(Side) ||
		!S.Pools.IsValidIndex(1 - Side) || !S.Boards.IsValidIndex(Side) || !S.Boards.IsValidIndex(1 - Side))
		return Best;
	const auto &Own = S.Boards[Side];
	const auto &Opp = S.Boards[1 - Side];
	const auto &Pool = S.Pools[Side];
	const bool bPreferHighestFace = S.Rules.AiLevel == EDiceAiLevel::Easy;
	const int32 Lead =
		UDiceScoreLibrary::ScoreBoard(Own, S.Rules.ScoreMode) - UDiceScoreLibrary::ScoreBoard(Opp, S.Rules.ScoreMode);
	int32 Free = 0, Capacity = 0;
	for (const auto &C : Own.Columns)
	{
		Free += C.Height - C.Dice.Num();
		Capacity += C.Height;
	}
	const float Pressure = FMath::Clamp(-Lead / 24.f, -1.f, 1.f);
	const float Attack = 1.f + 0.35f * Pressure;
	float BestValue = -FLT_MAX;
	bool Winning = false;
	for (const auto &D : Pool.Dice)
	{
		if (S.Phase == EDicePhase::Place && D.DieId != Pool.PendingDieId)
			continue;
#if WITH_DEV_AUTOMATION_TESTS
		const bool bBenchmarkPolicy = S.Rules.AiLevel == EDiceAiLevel::Hard;
		const float Risk = bBenchmarkPolicy ? ReplyChance(S, Side, D.Face) : 0.f;
#endif
		for (int32 C = 0; C < Own.Columns.Num(); ++C)
			for (int32 R = 0; R < Own.Columns[C].Height; ++R)
			{
				const auto FX = UDiceScoreLibrary::EvaluatePlacement(Own, Opp, C, D, S.Rules, R);
				if (FX.LandingRow == INDEX_NONE)
					continue;
				float Value = bPreferHighestFace ? D.Face * 1000.f + FX.OwnDelta - 0.9f * FX.OpponentDelta
												 : FX.OwnDelta - Attack * FX.OpponentDelta;
				const bool Win = Free == 1 && Lead + FX.OwnDelta - FX.OpponentDelta > 0;
				if (!bPreferHighestFace && Win)
					Value += 1.e6f;
#if WITH_DEV_AUTOMATION_TESTS
				if (bBenchmarkPolicy && Free > 1 && Opp.IsValidColumn(C) &&
					(!Opp.Columns[C].IsFull() || !FX.DestroyedRows.IsEmpty()) && !(R == 0 && S.Rules.bBottomImmune))
				{
					// Matching faces threaten the entire stack, not just the newly placed die.
					TArray<FDiceRoll> Safe = Own.Columns[C].Dice;
					const auto Exposed =
						UDiceScoreLibrary::GetDestroyedDiceIndices(Own, C, D.Face, S.Rules.bBottomImmune);
					for (int32 I = Exposed.Num() - 1; I >= 0; --I)
						Safe.RemoveAt(Exposed[I]);
					const int32 Loss = FX.OwnDelta + UDiceScoreLibrary::ScoreColumnAt(Own, C, S.Rules.ScoreMode) -
									   UDiceScoreLibrary::ScoreColumn(Safe, S.Rules.ScoreMode);
					Value -= Risk * Loss * (1.f - 0.3f * Pressure);
				}
#endif
				if (Value > BestValue)
				{
					BestValue = Value;
					Best.DieId = D.DieId;
					Best.Column = C;
					Best.Row = R;
					Winning = Win;
				}
			}
	}
	if (Best.DieId == INDEX_NONE)
		return Best;
	auto Commit = [&]() {
		Best.Action = S.Phase == EDicePhase::Draft ? EAction::Select : EAction::Place;
		return true;
	};
	auto TryWin = [&]() { return Sequence([&]() { return Winning; }, Commit); };
	auto TrySkill = [&]() {
		return Sequence(
			[&]() {
				if (bPreferHighestFace || S.Phase != EDicePhase::Draft || !S.Redraws.IsValidIndex(Side) ||
					S.Redraws[Side] <= 0)
					return false;
				const float Urgency = 1.f - float(Free) / FMath::Max(1, Capacity);
				return BestValue < 2.f + S.Redraws[Side] * 0.55f + Urgency + Pressure;
			},
			[&]() {
				Best.Action = EAction::Redraw;
				return true;
			});
	};
	Selector(TryWin, TrySkill, Commit);
	return Best;
}
} // namespace DiceAI
